import {readFile} from "node:fs/promises";
import assert from "node:assert/strict";
const {instance}=await WebAssembly.instantiate(await readFile(process.argv[2]),{env:{sine:Math.sin,cosine:Math.cos}});
const game=instance.exports;
function advance(seconds,dt=1/120){for(let i=0;i<Math.round(seconds/dt);++i)game.step(dt);}
const maxSpeed=320,startSpeed=maxSpeed*8/9,diagonal=Math.SQRT1_2,bodyHalfExtent=9.75;
const rampDistance=t=>t<=.05?startSpeed*t+(maxSpeed-startSpeed)*t*t/.1:maxSpeed*t-(maxSpeed-startSpeed)*.025;
const near=(actual,expected,label,tolerance=.1)=>assert.ok(Math.abs(actual-expected)<tolerance,label+": "+actual+" != "+expected);
function advanceExact(seconds){
 const dt=1/120;
 while(seconds>dt){game.step(dt);seconds-=dt;}
 if(seconds>0)game.step(seconds);
}
function advanceDistance(distance){
 const a=(maxSpeed-startSpeed)/.05;
 advanceExact(distance<=rampDistance(.05)?2*distance/(startSpeed+Math.sqrt(startSpeed*startSpeed+2*a*distance)):(distance+(maxSpeed-startSpeed)*.025)/maxSpeed);
}
function travel(d,distance){game.move(d);advanceDistance(distance);game.move(0);}
game.reset_regression();assert.equal(game.saw_enabled(),0);
assert.equal(game.collision_storage_ok(),1);
assert.equal(game.player_object_width(),52);
assert.equal(game.player_object_height(),52);
assert.equal(game.player_chunk_count(),4);
assert.ok(game.collision_object_count()>10,"Expected full level after reset; object count: "+game.collision_object_count());
assert.ok(game.collision_chunk_count()>game.collision_object_count());
assert.equal(game.fine_chunk_count(),0,"All chunks start coarse");
assert.ok(game.saw_quad_count()>2&&game.saw_quad_count()<58,"Merged rounded saw shape");
assert.equal(game.saw_contains_local(68.5,-11.5),0,"Rounded tip corner is outside");
assert.equal(game.saw_contains_local(68.5,0),1,"Rounded tip reaches new length");
assert.equal(game.saw_contains_local(40,9.5),1,"Narrow bar edge");
assert.equal(game.saw_contains_local(40,10.5),0,"Narrow bar excludes old edge");
assert.equal(game.saw_contains_local(40,12.5),0,"Outside straight bar");
game.set_saw_enabled(1);game.press(1);advance(.025);
assert.ok(game.saw_chain_phase()>0,"Chain advances with motor");
game.press(0);const phase=game.saw_chain_phase();advance(.025);
assert.equal(game.saw_chain_phase(),phase,"Chain stops with motor");
game.set_saw_enabled(0);game.reset_regression();
const initialX=game.player_x(),initialY=game.player_y();
game.move_axes(0,-1,4);
near(game.movement_velocity_y(),-startSpeed,"Immediate north starting velocity");
advance(.025);near(game.movement_velocity_y(),-(startSpeed+maxSpeed)/2,"Halfway ramp");
advance(.025);near(game.movement_velocity_y(),-maxSpeed,"Speed cap at 50 ms");
advance(.1);near(game.player_y(),initialY-rampDistance(.15),"Integrated north distance");
const northY=game.player_y();
game.move_axes(-1,-1,3);
near(game.movement_velocity_y(),-maxSpeed*diagonal,"Normalized north component");
near(Math.hypot(game.movement_velocity_x(),game.movement_velocity_y()),maxSpeed,"No speed dip when adding west");
advance(.15);
near(game.player_y(),northY-48*diagonal,"North diagonal distance");
near(game.player_x(),initialX-48*diagonal,"West diagonal distance");
game.move_axes(1,-1,1);
near(Math.hypot(game.movement_velocity_x(),game.movement_velocity_y()),maxSpeed,"No speed dip on diagonal reversal");
advance(.15);near(game.player_y(),northY-96*diagonal,"North component survives reversal");
near(game.player_x(),initialX,"Symmetric reversal");
game.move_axes(0,-1,4);assert.equal(game.movement_velocity_x(),0);
near(game.movement_velocity_y(),-maxSpeed,"Removing west restores full cardinal speed");
const releaseX=game.player_x();advance(.1);assert.equal(game.player_x(),releaseX);
game.move_axes(0,0,0);const stopX=game.player_x(),stopY=game.player_y();advance(.3);
assert.equal(game.player_x(),stopX);assert.equal(game.player_y(),stopY);
assert.equal(game.movement_velocity_x(),0);assert.equal(game.movement_velocity_y(),0);
game.move_axes(1,0,1);advance(.15);game.move_axes(-1,0,3);
near(game.movement_velocity_x(),-startSpeed,"Immediate cardinal reversal");
for(const [x,y,face] of [[1,0,1],[-1,0,3],[0,1,2],[0,-1,4],[1,1,1],[-1,1,3],[1,-1,4],[-1,-1,4]]){
 for(const dt of [1/120,1/60,1/30]){
  game.reset_regression();game.move_axes(x,y,face);
  near(Math.hypot(game.movement_velocity_x(),game.movement_velocity_y()),startSpeed,"Equal initial speed in eight directions");
  advance(.2,dt);
  near(Math.hypot(game.player_x()-initialX,game.player_y()-initialY),rampDistance(.2),"Equal travel distance in eight directions");
  near(Math.hypot(game.movement_velocity_x(),game.movement_velocity_y()),maxSpeed,"Equal maximum speed");
 }
}
game.reset_regression();game.move_axes(1,0,1);
for(let i=0;i<12;++i){game.move_axes(1,0,1);game.step(1/120);}
near(game.movement_velocity_x(),maxSpeed,"Repeated input preserves ramp");
near(game.player_x(),initialX+rampDistance(.1),"Repeated input distance");
game.reset_regression();travel(3,180);game.move(4);game.press(1);advance(1);
assert.equal(game.active(),0);assert.equal(game.terrain_cut_count(),0);
assert.ok(game.player_y()>=1040+bodyHalfExtent-.01&&game.player_y()<1053.5,"Smaller body still blocked by intact wall");
const blockedX=game.player_x(),blockedY=game.player_y();
game.move_axes(-1,-1,3);advance(.15);
assert.ok(game.player_x()<blockedX-30,"Slide along wall");
assert.ok(Math.abs(game.player_y()-blockedY)<3,"Wall still blocks north");
console.log("PASS normalized eight-direction speed, acceleration, rollover, stop and wall sliding");
// Saw visibility and motor activation must not alter free-space movement.
for(const enabled of [0,1]){
 game.set_saw_enabled(enabled);game.reset_regression();game.press(1);game.move_axes(1,1,1);
 near(game.movement_velocity_x(),startSpeed*diagonal,"Saw-independent start x");
 near(game.movement_velocity_y(),startSpeed*diagonal,"Saw-independent start y");
 advance(.05);near(game.movement_velocity_x(),maxSpeed*diagonal,"Saw-independent cap");
 near(game.player_x(),initialX+rampDistance(.05)*diagonal,"Saw-independent distance x");
 near(game.player_y(),initialY+rampDistance(.05)*diagonal,"Saw-independent distance y");
 game.move_axes(-1,1,3);near(game.movement_velocity_x(),-maxSpeed*diagonal,"Saw-independent reversal");
 near(game.movement_velocity_y(),maxSpeed*diagonal,"Saw-independent orthogonal velocity");
 game.move_axes(0,0,0);game.press(0);assert.equal(game.movement_velocity_x(),0);assert.equal(game.active(),0);
}
// Preserve the earlier saw tests, now using the same movement physics.
game.set_saw_enabled(1);
game.reset_regression();const x=game.player_x(),y=game.player_y();
game.move(4);advance(1);assert.ok(game.player_y()<y-270);assert.equal(game.facing_direction(),4);
assert.ok(Math.abs(game.camera_y()-(game.player_y()-270))<.01);
assert.equal(game.terrain_cut_count(),0);assert.equal(game.cut_count(),0);
game.move(0);const stopped=game.player_y();advance(.2);assert.equal(game.player_y(),stopped);
game.reset_regression();travel(3,180);game.move(4);advance(1);
assert.ok(game.player_y()>=1040+bodyHalfExtent-.01&&game.player_y()<1053.5,"Wall blocks entrance without saw");
game.press(1);advance(.7);assert.ok(game.player_y()<900);assert.ok(game.terrain_cut_count()>0);
assert.ok(game.fine_chunk_count()>0&&game.fine_chunk_count()<game.collision_chunk_count(),"Only damaged chunks switch layers");
assert.equal(game.collision_storage_ok(),1);
game.reset_regression();game.move(4);advance(1);game.move(1);game.press(1);advance(2);
assert.ok(game.player_x()<=1544-bodyHalfExtent+.1,"Steel wall must stop movement");
assert.equal(game.terrain_at(386,225),2);
game.reset_regression();assert.equal(game.terrain_cut_count(),0);assert.equal(game.terrain_at(275,258),1);
assert.equal(game.fine_chunk_count(),0,"Reset restores coarse collision");
game.reset_regression();assert.equal(game.roof_visible(),1);
game.move(4);advance(.7);game.move(0);
assert.equal(game.roof_visible(),0,"Roof hidden inside house");
game.render();assert.equal(game.roof_visible(),0,"Rendering does not change roof state");
game.move(2);advance(.7);game.move(0);
assert.equal(game.roof_visible(),1,"Roof visible after leaving house");
game.reset_regression();
console.log("PASS free movement, camera, door, wall collision, wall cutting, steel, roof and reset");
// Movement remains immediate, while a quarter turn takes 150 ms.
game.reset_regression();game.move(1);advance(.075);
assert.ok(game.player_x()>x+20);assert.ok(Math.abs(game.player_y()-y)<.01);
assert.ok(Math.abs(game.saw_angle()-7*Math.PI/4)<.002,"Intermediate 315-degree angle");
advance(.075);assert.ok(Math.min(Math.abs(game.saw_angle()),Math.abs(game.saw_angle()-2*Math.PI))<.002);
game.move(4);advance(.075);assert.ok(Math.abs(game.saw_angle()-7*Math.PI/4)<.002);
advance(.075);assert.ok(Math.abs(game.saw_angle()-3*Math.PI/2)<.002);
// The last perpendicular movement anchors both directions without a held key.
const angleFor=d=>(d-1)*Math.PI/2;
function nearAngle(d,label){
 const delta=game.saw_angle()-angleFor(d);
 assert.ok(Math.abs(Math.atan2(Math.sin(delta),Math.cos(delta)))<.003,label);
}
function faceAndStop(d){game.move(d);game.move(0);}
for(const reference of [1,2,3,4]){
 const left=(reference+2)%4+1,right=reference%4+1;
 game.reset_regression();game.move(reference);advance(.35);game.move(0);nearAngle(reference,"Reference facing");
 faceAndStop(left);advance(.15);nearAngle(left,"Left endpoint");
 assert.equal(game.turn_reference(),reference);
 faceAndStop(right);advance(.15);nearAngle(reference,"Left to right through remembered reference");
 advance(.15);nearAngle(right,"Right endpoint");
 faceAndStop(left);advance(.15);nearAngle(reference,"Right to left through remembered reference");
 advance(.15);nearAngle(left,"Left endpoint again");
 // Reverse before completing the quarter-turn, with no key held.
 faceAndStop(reference);advance(.15);faceAndStop(left);advance(.075);
 faceAndStop(right);advance(.075);nearAngle(reference,"Partial swing reverses through reference");
 advance(.15);nearAngle(right,"Right endpoint after reversal");
 assert.equal(game.turn_reference(),reference);
 // A new perpendicular movement reverses the preferred semicircle.
 const opposite=(reference+1)%4+1;
 game.move(opposite);advance(.35);game.move(0);
 faceAndStop(left);advance(.15);nearAngle(left,"New reference left endpoint");
 faceAndStop(right);advance(.15);nearAngle(opposite,"Latest perpendicular movement replaces old reference");
}
game.reset_regression();assert.equal(game.turn_reference(),0);
console.log("PASS remembered forward and return swings, early reversal and reference changes on all axes");
// Swing across the north-facing wall without moving the character or holding Up.
game.reset_regression();travel(3,111.22);travel(4,108.42);
faceAndStop(3);advance(.15);
const swingX=game.player_x(),swingY=game.player_y();
const wallX=Math.floor(swingX/4),wallY=Math.floor((swingY-48)/4);
assert.equal(game.terrain_at(wallX,wallY),1,"Wall in forward arc starts intact");
game.press(1);faceAndStop(1);advance(.3);
assert.equal(game.terrain_at(wallX,wallY),0,"Forward sweep cuts through north wall");
assert.equal(game.player_x(),swingX);assert.equal(game.player_y(),swingY);
game.press(0);
// Stop the body outside the south wall; swing the saw without translating.
game.reset_regression();travel(3,111.22);travel(4,108.42);
travel(1,6.42);advance(.2);
game.move(4);game.move(0);advance(.075);
const sx=game.player_x(),sy=game.player_y();
const hitX=Math.floor((sx+40)/4),hitY=Math.floor((sy-44)/4);
const missX=Math.floor((sx+4)/4),missY=hitY;
assert.equal(game.terrain_at(hitX,hitY),1,"Intermediate-angle target");
assert.equal(game.terrain_at(missX,missY),1,"AABB corner target");
game.press(1);game.step(.001);
assert.equal(game.terrain_at(hitX,hitY),0,"Rotating saw must cut diagonal material");
assert.equal(game.terrain_at(missX,missY),1,"AABB corner must survive");
assert.equal(game.player_x(),sx);assert.equal(game.player_y(),sy);
game.press(0);const cut=game.terrain_cut_count();advance(.2);assert.equal(game.terrain_cut_count(),cut);
console.log("PASS shortest turn, immediate movement, real diagonal cutting and OBB corner rejection");
// A 24-unit blade and 19.5-unit body have less clearance than before.
// Test the actual narrower cut with motor off, without drilling assistance.
function prepareNorthSlit(){
 game.reset_regression();travel(3,112);travel(4,110);advance(.3);
 game.press(1);advance(.05);game.press(0);
 assert.ok(game.terrain_cut_count()>0,"North slit cut");
 assert.equal(game.terrain_at(289,257),0,"North slit left edge");
 assert.equal(game.terrain_at(295,257),1,"North slit adjacent wall remains");
}
function prepareEastSlit(){
 game.reset_regression();travel(3,320);travel(4,270);game.move(1);game.move(0);advance(.3);
 game.press(1);advance(.05);game.press(0);
 assert.ok(game.terrain_cut_count()>0,"East slit cut");
 assert.equal(game.terrain_at(252,227),0,"East slit upper edge");
 assert.equal(game.terrain_at(252,233),1,"East slit adjacent wall remains");
}
prepareNorthSlit();let slitCut=game.terrain_cut_count();
travel(1,2);game.move(4);advance(.25);
assert.ok(game.player_y()<1024-bodyHalfExtent,"Slightly offset body passes north slit");
assert.equal(game.terrain_cut_count(),slitCut,"Motor off: no extra widening");
prepareNorthSlit();slitCut=game.terrain_cut_count();
travel(1,10);game.move(4);advance(.25);
assert.ok(game.player_y()>=1024-bodyHalfExtent,"Large offset blocked by slender cut");
assert.equal(game.terrain_cut_count(),slitCut,"Motor off: no extra widening");
prepareEastSlit();slitCut=game.terrain_cut_count();
travel(2,2);game.move(1);advance(.25);
assert.ok(game.player_x()>1016+bodyHalfExtent,"Slightly offset body passes east slit");
assert.equal(game.terrain_cut_count(),slitCut,"Motor off: no extra widening");
console.log("PASS slender straight slits and real offset clearance with motor off");
for(const dt of [1/120,1/60,1/30,.035]){
 game.start_bot();let steps=0;while(game.running_bot()&&steps++<20000)game.step(dt);
 assert.equal(game.bot_result(),1);assert.equal(game.cut_count(),game.count());assert.equal(game.remaining(),0);assert.equal(game.level_complete(),1);
 assert.ok(game.terrain_cut_count()>0);
 assert.equal(game.collision_storage_ok(),1);
 console.log("PASS dt="+dt+": "+game.cut_count()+"/"+game.count());
}

game.reset_regression();
assert.equal(game.animation_layer(),0);
assert.equal(game.texture_layers(),5);
assert.equal(game.instance_stride(),16);
game.move_axes(1,0,1);
for(let i=0;i<3;i++)game.step(1/120);
assert.equal(game.animation_index(),3);
assert.equal(game.animation_frame_x(),0);
const before=game.animation_index(),beforeX=game.player_x();
const rendered=game.render();
const data=new Float32Array(game.memory.buffer,game.instance_data(),rendered*game.instance_stride());
let textured=0;
for(let i=0;i<data.length;i+=game.instance_stride())if(data[i+8]===1&&data[i+11]===1){textured++;}
assert.equal(textured,1,"Player submits one textured instance");
game.render();game.render();
assert.equal(game.animation_index(),before,"Draw does not advance animation");
assert.equal(game.player_x(),beforeX,"Draw does not advance movement");
game.step(1/120);
assert.equal(game.animation_frame_x(),52,"Four ticks per sprite frame");
for(let i=4;i<32;i++)game.step(1/120);
assert.equal(game.animation_index(),0,"Shared clip loops after 32 ticks");
game.move(0);assert.equal(game.animation_layer(),0,"Idle uses independent texture layer");
console.log("PASS tick-based shared animation, textured instance and draw independence");

function sampleTimeScale(scale){
 game.reset_regression();game.set_saw_enabled(1);game.move_axes(1,0,1);game.press(1);
 const x=game.player_x();
 for(let i=0;i<12;++i)game.step(scale/120);
 return {distance:game.player_x()-x,cursor:game.animation_position(),time:game.time_value()};
}
const normal=sampleTimeScale(1),half=sampleTimeScale(.5);
near(normal.cursor,12,"Normal animation time",.0001);
near(half.cursor,6,"Half-speed animation time",.0001);
near(normal.time,2*half.time,"Half-speed simulation time",.0001);
near(normal.distance,rampDistance(.1),"Normal movement",.1);
near(half.distance,rampDistance(.05),"Half-speed movement",.1);
const pausedCursor=game.animation_position(),pausedPhase=game.saw_chain_phase();
game.step(0);game.render();
assert.equal(game.animation_position(),pausedCursor);
assert.equal(game.saw_chain_phase(),pausedPhase);
console.log("PASS scaled simulation time and zero-dt pause");


// The production patrol uses the real collision object, not a visual-only offset.
game.reset();const enemyStart=game.enemy_x(0);
advance(.25);assert.ok(game.enemy_x(0)>enemyStart+5,"Enemy patrol advances");
const enemyBeforeDraw=game.enemy_x(0);game.render();game.render();
assert.equal(game.enemy_x(0),enemyBeforeDraw,"Draw does not move enemies");
advance(1);assert.ok(Math.abs(game.enemy_x(0)-enemyStart)<=18.01,"Bounded patrol");
assert.equal(game.collision_storage_ok(),1);
console.log("PASS moving destructible enemy and read-only draw");

// Normal play uses the larger animated crowd, the original bot keeps its 3 targets.
game.reset();assert.equal(game.inhabitants(),55);assert.equal(game.remaining(),55);assert.equal(game.level_complete(),0);
game.render();assert.ok(game.light_count()>=1&&game.light_count()<=8);
assert.equal(game.collision_storage_ok(),1);
const walkers=Array.from({length:50},(_,i)=>[game.enemy_x(i+5),game.enemy_y(i+5),game.enemy_animation(i+5)]);
const standing=[game.enemy_x(4),game.enemy_y(4)];
advance(.25);
assert.ok(walkers.filter(([x,y],i)=>Math.hypot(game.enemy_x(i+5)-x,game.enemy_y(i+5)-y)>5).length>=45);
assert.ok(walkers.filter(([x,y,a],i)=>game.enemy_animation(i+5)!==a).length>=45);
assert.deepEqual([game.enemy_x(4),game.enemy_y(4)],standing);
const beforeCrowd=game.enemy_animation(5);game.render();game.render();assert.equal(game.enemy_animation(5),beforeCrowd);
assert.equal(game.collision_storage_ok(),1);
console.log("PASS 50 outdoor walkers, 5 indoor inhabitants and shared animation");

// A real cut produces persistent decals in the house as well as transient effects.
game.reset_regression();game.set_saw_enabled(1);game.move(4);game.press(1);advance(1);game.move(0);game.press(0);advance(1.3);
assert.ok(game.cut_count()>0&&game.stain_count()>0,"Indoor cuts leave persistent ground decals");
assert.ok(game.effect_pulse_count()>0,"Timed cut accents execute during real gameplay");
assert.ok(game.particle_count()<=3000,"Transient particle capacity remains bounded");
const n=game.render(),instances=new Float32Array(game.memory.buffer,game.instance_data(),n*game.instance_stride());
let stain=-1,actor=-1;
for(let i=0;i<n;++i){const o=i*game.instance_stride();if(instances[o+8]===1&&instances[o+11]===4&&Math.round(instances[o+13]*game.texture_height())===112&&Math.round(instances[o+12]*game.texture_width())>=256&&Math.round(instances[o+12]*game.texture_width())<=384)stain=i;if(instances[o+8]===1&&instances[o+11]===0)actor=i;}
assert.ok(stain>=0&&actor>stain,"Blood textures submitted before the player");
game.reset();assert.equal(game.stain_count(),0);
console.log("PASS indoor persistent decals and effect draw order");
