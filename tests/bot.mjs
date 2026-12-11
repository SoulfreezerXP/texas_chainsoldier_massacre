import { readFile } from "node:fs/promises";
import assert from "node:assert/strict";
const {instance}=await WebAssembly.instantiate(await readFile(process.argv[2]),{env:{sine:Math.sin,cosine:Math.cos}});
const game=instance.exports;
function advance(seconds,dt=1/120){for(let i=0;i<Math.round(seconds/dt);++i)game.step(dt);}
game.reset();const x=game.player_x(),y=game.player_y();
game.move(1);advance(1);assert.ok(game.player_x()>x+400);assert.ok(game.camera_x()>0);assert.equal(game.cut_count(),0);
game.move(0);const stopped=game.player_x();advance(.2);assert.equal(game.player_x(),stopped);
game.move(-1);advance(.1);assert.ok(game.player_x()<stopped);assert.equal(game.facing_direction(),-1);
game.reset();game.jump();advance(.4);assert.ok(game.player_y()<y-300);assert.ok(game.camera_y()<y-540*.73);advance(2);assert.ok(Math.abs(game.player_y()-y)<1);
game.reset();game.move(1);advance(2.5);game.move(0);const before=game.player_y();
game.drill(1);game.press(1);advance(2);assert.ok(game.terrain_cut_count()>100);assert.ok(game.player_y()>before+300);
assert.equal(game.terrain_at(224,90),2,"Steel boundary must survive");
advance(3);assert.ok(game.player_y()<=166*8+.1,"Steel floor must stop drilling");
game.reset();assert.equal(game.terrain_cut_count(),0);assert.equal(game.terrain_at(140,78),1);
// State-dependent Up: ground requests a jump, airborne requests aim without a second jump.
game.reset();assert.equal(game.request_up(),0);assert.equal(game.saw_direction(),0);
advance(.15);assert.equal(game.on_ground(),0);assert.equal(game.request_up(),1);
game.drill(-1);assert.equal(game.saw_direction(),-1);advance(.25);
assert.ok(game.player_y()<y-300);game.drill(0);advance(2);
assert.equal(game.on_ground(),1);assert.equal(game.request_up(),0);
// Jump while moving: both axes advance in the same simulation interval.
game.reset();game.move(1);game.jump();advance(.4);
assert.ok(game.player_x()>x+150);assert.ok(game.player_y()<y-300);
// Drill down, then reverse vertically and move through the dirt wall.
game.reset();game.move(1);advance(2.5);game.move(0);
game.drill(1);game.press(1);advance(.45);
const tunnelX=game.player_x(),tunnelY=game.player_y();
assert.ok(tunnelY>y+100);
game.move(1);game.jump();advance(.25);
assert.ok(game.player_x()>tunnelX+90,"Horizontal travel through dirt");
assert.ok(game.player_y()<tunnelY-150,"Drill jump must clear tunnel ceiling");
game.reset();game.move(1);advance(2.5);game.move(0);game.drill(1);game.press(1);advance(2);
game.move(1);advance(3);
assert.ok(game.player_x()<=224*8-12+.1,"Steel wall must block movement");
assert.equal(game.terrain_at(224,90),2);
// Cut an overhead cell outside the body clearance, then jump with the saw up.
game.reset();game.move(1);advance(2.5);game.move(0);
game.drill(1);game.press(1);advance(2);
game.move(1);advance(.35);game.move(0);
const roofX=Math.floor(game.player_x()/8),roofY=Math.floor((game.player_y()-100)/8);
assert.equal(game.terrain_at(roofX,roofY),1,"Overhead dirt before cut");
game.drill(-1);assert.equal(game.saw_direction(),-1);advance(.05);
assert.equal(game.terrain_at(roofX,roofY),0,"Upward blade must cut overhead dirt");
const undergroundY=game.player_y();game.jump();advance(.25);
assert.ok(game.player_y()<undergroundY-150,"Upward saw must allow tunnel jump");
game.drill(0);assert.equal(game.saw_direction(),0);
game.reset();assert.equal(game.saw_direction(),0);
console.log("PASS movement, diagonal jump, drilling, upward cutting, tunnel clearance, steel and reset");
for(const dt of [1/120,1/60,1/30,.035]){
 game.start_bot();let steps=0;while(game.running_bot()&&steps++<20000)game.step(dt);
 assert.equal(game.bot_result(),1);assert.equal(game.count(),1176);assert.equal(game.cut_count(),game.count());
 console.log("PASS dt="+dt+": "+game.cut_count()+"/"+game.count());
}
