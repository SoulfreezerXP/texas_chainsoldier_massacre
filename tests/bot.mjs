import {readFile} from "node:fs/promises";
import assert from "node:assert/strict";
const {instance}=await WebAssembly.instantiate(await readFile(process.argv[2]),{env:{sine:Math.sin,cosine:Math.cos}});
const game=instance.exports;
function advance(seconds,dt=1/120){for(let i=0;i<Math.round(seconds/dt);++i)game.step(dt);}
game.reset();
assert.equal(game.saw_enabled(),0);
const initialX=game.player_x(),initialY=game.player_y();
game.move_axes(0,-1,4);advance(.15);
const northY=game.player_y();
game.move_axes(-1,-1,3);advance(.15);
assert.ok(Math.abs(game.player_y()-(northY-42))<.1,"North speed must not decrease");
assert.ok(Math.abs(game.player_x()-(initialX-42))<.1);
game.move_axes(1,-1,1);advance(.15);
assert.ok(Math.abs(game.player_y()-(northY-84))<.1,"North speed survives reversal");
assert.ok(Math.abs(game.player_x()-initialX)<.1);
game.move_axes(0,0,0);const stopX=game.player_x(),stopY=game.player_y();advance(.3);
assert.equal(game.player_x(),stopX);assert.equal(game.player_y(),stopY);
game.reset();game.move_axes(0,1,2);advance(.2);
const southY=game.player_y();game.move_axes(-1,1,3);advance(.15);
assert.ok(Math.abs(game.player_y()-(southY+42))<.1,"South speed must not decrease");
game.reset();game.move_axes(1,0,1);advance(.2);
const eastX=game.player_x();game.move_axes(1,-1,4);advance(.15);
assert.ok(Math.abs(game.player_x()-(eastX+42))<.1,"East speed must not decrease");
game.reset();game.move_axes(-1,0,3);advance(.2);
const westX=game.player_x();game.move_axes(-1,1,2);advance(.15);
assert.ok(Math.abs(game.player_x()-(westX-42))<.1,"West speed must not decrease");
game.reset();game.move(3);advance(.65);game.move(4);game.press(1);advance(1);
assert.equal(game.active(),0);assert.equal(game.terrain_cut_count(),0);
assert.ok(game.player_y()>=1053&&game.player_y()<1058);
const blockedX=game.player_x(),blockedY=game.player_y();
game.move_axes(-1,-1,3);advance(.15);
assert.ok(game.player_x()<blockedX-40,"Slide along wall");
assert.ok(Math.abs(game.player_y()-blockedY)<3,"Wall still blocks north");
console.log("PASS independent movement axes, full component speed, wall sliding and disabled saw");
// Preserve the earlier saw tests, using explicit opt-in.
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
