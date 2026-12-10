import { readFile } from "node:fs/promises";
import assert from "node:assert/strict";

const { instance } = await WebAssembly.instantiate(await readFile(process.argv[2]), {
    env: { sine: Math.sin, cosine: Math.cos }
});
const game = instance.exports;
game.reset();
assert.equal(game.cut_count(), 0);
const initialX = game.player_x();
game.move(1);
for (let i = 0; i < 180; ++i) game.step(1 / 60);
assert.ok(game.player_x() > initialX + 400);
assert.ok(game.camera_x() > 0);
assert.equal(game.cut_count(), 0, "Walking alone must not cut");
game.move(0);
const stopped = game.player_x();
game.step(1 / 60);
assert.equal(game.player_x(), stopped);
game.move(-1);
game.step(1 / 60);
assert.ok(game.player_x() < stopped);
assert.equal(game.facing_direction(), -1);
game.reset();
assert.equal(game.camera_x(), 0);
assert.equal(game.player_x(), initialX);
console.log("PASS movement, facing, camera, reset and inactive saw");

for (const dt of [1 / 120, 1 / 60, 1 / 30, 0.035]) {
    game.start_bot();
    let steps = 0;
    while (game.running_bot() && steps++ < 20000) game.step(dt);
    assert.equal(game.bot_result(), 1);
    assert.equal(game.count(), 392);
    assert.equal(game.cut_count(), game.count());
    console.log("PASS dt=" + dt + ": " + game.cut_count() + "/" + game.count());
}
