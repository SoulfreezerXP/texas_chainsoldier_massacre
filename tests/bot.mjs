import {readFile} from "node:fs/promises";
import assert from "node:assert/strict";
const {instance}=await WebAssembly.instantiate(await readFile(process.argv[2]),{env:{sine:Math.sin,cosine:Math.cos}});
const game=instance.exports;
function advance(seconds,dt=1/120){for(let i=0;i<Math.round(seconds/dt);++i)game.step(dt);}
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
// Movement remains immediate, while a quarter turn takes 100 ms.
game.reset();game.move(1);advance(.05);
assert.ok(game.player_x()>x+13);assert.ok(Math.abs(game.player_y()-y)<.01);
assert.ok(Math.abs(game.saw_angle()-7*Math.PI/4)<.002,"Intermediate 315-degree angle");
advance(.05);assert.ok(Math.min(Math.abs(game.saw_angle()),Math.abs(game.saw_angle()-2*Math.PI))<.002);
game.move(4);advance(.05);assert.ok(Math.abs(game.saw_angle()-7*Math.PI/4)<.002);
advance(.05);assert.ok(Math.abs(game.saw_angle()-3*Math.PI/2)<.002);
// Stop the body outside the south wall; swing the saw without translating.
game.reset();game.move(3);advance(.4);game.move(4);advance(.39);
game.move(1);advance(.025);game.move(0);advance(.2);
game.move(4);game.move(0);advance(.05);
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
