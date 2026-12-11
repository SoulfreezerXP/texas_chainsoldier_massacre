import {readFile} from "node:fs/promises";
import assert from "node:assert/strict";
const {instance}=await WebAssembly.instantiate(await readFile(process.argv[2]),{env:{sine:Math.sin,cosine:Math.cos}});
const game=instance.exports;
function advance(seconds,dt=1/120){for(let i=0;i<Math.round(seconds/dt);++i)game.step(dt);}
const maxSpeed=280,startSpeed=maxSpeed*8/9;
const rampDistance=t=>t<=.05?startSpeed*t+(maxSpeed-startSpeed)*t*t/.1:maxSpeed*t-(maxSpeed-startSpeed)*.025;
const near=(actual,expected,label,tolerance=.1)=>assert.ok(Math.abs(actual-expected)<tolerance,label+": "+actual+" != "+expected);
game.reset();
assert.equal(game.saw_enabled(),0);
const initialX=game.player_x(),initialY=game.player_y();
game.move_axes(0,-1,4);
near(game.movement_velocity_y(),-startSpeed,"Immediate north starting velocity");
advance(.025);near(game.movement_velocity_y(),-(startSpeed+maxSpeed)/2,"Halfway ramp");
advance(.025);near(game.movement_velocity_y(),-maxSpeed,"Speed cap at 50 ms");
advance(.1);near(game.player_y(),initialY-rampDistance(.15),"Integrated north distance");
const northY=game.player_y();
game.move_axes(-1,-1,3);
near(game.movement_velocity_y(),-maxSpeed,"Adding west preserves north velocity");
advance(.15);
near(game.player_y(),northY-42,"North speed must not decrease");
near(game.player_x(),initialX-rampDistance(.15),"West acceleration");
game.move_axes(1,-1,1);
near(game.movement_velocity_x(),startSpeed,"Immediate reversal");
near(game.movement_velocity_y(),-maxSpeed,"Reversal preserves other axis");
advance(.15);
near(game.player_y(),northY-84,"North speed survives reversal");
near(game.player_x(),initialX,"Symmetric reversal");
game.move_axes(0,-1,4);assert.equal(game.movement_velocity_x(),0);
const releaseX=game.player_x();advance(.1);assert.equal(game.player_x(),releaseX);
game.move_axes(0,0,0);const stopX=game.player_x(),stopY=game.player_y();advance(.3);
assert.equal(game.player_x(),stopX);assert.equal(game.player_y(),stopY);
assert.equal(game.movement_velocity_x(),0);assert.equal(game.movement_velocity_y(),0);
for(const [x,y,face,addX,addY,addFace] of [[0,1,2,-1,1,3],[1,0,1,1,-1,4],[-1,0,3,-1,1,2]]){
 game.reset();game.move_axes(x,y,face);advance(.15);
 const beforeX=game.player_x(),beforeY=game.player_y();
 game.move_axes(addX,addY,addFace);advance(.15);
 if(x)near(game.player_x(),beforeX+x*42,"Horizontal speed must not decrease");
 if(y)near(game.player_y(),beforeY+y*42,"Vertical speed must not decrease");
}
// Repeated unchanged input must not restart the acceleration ramp.
game.reset();game.move_axes(1,0,1);
for(let i=0;i<12;++i){game.move_axes(1,0,1);game.step(1/120);}
near(game.movement_velocity_x(),maxSpeed,"Repeated input preserves ramp");
near(game.player_x(),initialX+rampDistance(.1),"Repeated input distance");
// Identical ramp distance at multiple step sizes.
for(const dt of [1/120,1/60,1/30]){
 game.reset();game.move_axes(1,-1,1);advance(.2,dt);
 near(game.player_x(),initialX+rampDistance(.2),"Step-independent x");
 near(game.player_y(),initialY-rampDistance(.2),"Step-independent y");
}
game.reset();game.move(3);advance(.65);game.move(4);game.press(1);advance(1);
assert.equal(game.active(),0);assert.equal(game.terrain_cut_count(),0);
assert.ok(game.player_y()>=1053&&game.player_y()<1058);
const blockedX=game.player_x(),blockedY=game.player_y();
game.move_axes(-1,-1,3);advance(.15);
assert.ok(game.player_x()<blockedX-40,"Slide along wall");
assert.ok(Math.abs(game.player_y()-blockedY)<3,"Wall still blocks north");
console.log("PASS independent acceleration, immediate stop/reversal, full component speed, wall sliding and disabled saw");
// Saw visibility and motor activation must not alter free-space movement.
for(const enabled of [0,1]){
 game.set_saw_enabled(enabled);game.reset();game.press(1);game.move_axes(1,1,1);
 near(game.movement_velocity_x(),startSpeed,"Saw-independent start x");
 near(game.movement_velocity_y(),startSpeed,"Saw-independent start y");
 advance(.05);near(game.movement_velocity_x(),maxSpeed,"Saw-independent cap");
 near(game.player_x(),initialX+rampDistance(.05),"Saw-independent distance x");
 near(game.player_y(),initialY+rampDistance(.05),"Saw-independent distance y");
 game.move_axes(-1,1,3);near(game.movement_velocity_x(),-startSpeed,"Saw-independent reversal");
 near(game.movement_velocity_y(),maxSpeed,"Saw-independent orthogonal velocity");
 game.move_axes(0,0,0);game.press(0);assert.equal(game.movement_velocity_x(),0);assert.equal(game.active(),0);
}
// Preserve the earlier saw tests, now using the same movement physics.
game.set_saw_enabled(1);
game.reset();const x=game.player_x(),y=game.player_y();
game.move(4);advance(1);assert.ok(game.player_y()<y-270);assert.equal(game.facing_direction(),4);
assert.ok(Math.abs(game.camera_y()-(game.player_y()-270))<.01);
assert.equal(game.terrain_cut_count(),0);assert.equal(game.cut_count(),0);
game.move(0);const stopped=game.player_y();advance(.2);assert.equal(game.player_y(),stopped);
game.reset();game.move(3);advance(.65);game.move(4);advance(1);
assert.ok(game.player_y()>=1053&&game.player_y()<1058,"Wall blocks entrance without saw");
game.press(1);advance(.7);assert.ok(game.player_y()<900);assert.ok(game.terrain_cut_count()>0);
game.reset();game.move(4);advance(1);game.move(1);game.press(1);advance(2);
assert.ok(game.player_x()<=1544-13+.1,"Steel wall must stop movement");
assert.equal(game.terrain_at(386,225),2);
game.reset();assert.equal(game.terrain_cut_count(),0);assert.equal(game.terrain_at(275,258),1);
console.log("PASS free movement, camera, door, wall collision, wall cutting, steel and reset");
// Movement remains immediate, while a quarter turn takes 150 ms.
game.reset();game.move(1);advance(.075);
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
 game.reset();game.move(reference);advance(.35);game.move(0);nearAngle(reference,"Reference facing");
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
game.reset();assert.equal(game.turn_reference(),0);
console.log("PASS remembered forward and return swings, early reversal and reference changes on all axes");
// Swing across the north-facing wall without moving the character or holding Up.
game.reset();game.move(3);advance(.4);game.move(4);advance(.39);game.move(0);
faceAndStop(3);advance(.15);
const swingX=game.player_x(),swingY=game.player_y();
const wallX=Math.floor(swingX/4),wallY=Math.floor((swingY-48)/4);
assert.equal(game.terrain_at(wallX,wallY),1,"Wall in forward arc starts intact");
game.press(1);faceAndStop(1);advance(.3);
assert.equal(game.terrain_at(wallX,wallY),0,"Forward sweep cuts through north wall");
assert.equal(game.player_x(),swingX);assert.equal(game.player_y(),swingY);
game.press(0);
// Stop the body outside the south wall; swing the saw without translating.
game.reset();game.move(3);advance(.4);game.move(4);advance(.39);
game.move(1);advance(.025);game.move(0);advance(.2);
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
for(const dt of [1/120,1/60,1/30,.035]){
 game.start_bot();let steps=0;while(game.running_bot()&&steps++<20000)game.step(dt);
 assert.equal(game.bot_result(),1);assert.equal(game.cut_count(),game.count());
 assert.ok(game.terrain_cut_count()>0);
 console.log("PASS dt="+dt+": "+game.cut_count()+"/"+game.count());
}
