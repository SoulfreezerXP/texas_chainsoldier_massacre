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
for(const dt of [1/120,1/60,1/30,.035]){
 game.start_bot();let steps=0;while(game.running_bot()&&steps++<20000)game.step(dt);
 assert.equal(game.bot_result(),1);assert.equal(game.cut_count(),game.count());
 assert.ok(game.terrain_cut_count()>0);
 console.log("PASS dt="+dt+": "+game.cut_count()+"/"+game.count());
}
