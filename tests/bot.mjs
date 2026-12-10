import { readFile } from "node:fs/promises";
import assert from "node:assert/strict";

const { instance } = await WebAssembly.instantiate(await readFile(process.argv[2]), {
    env: { sine: Math.sin, cosine: Math.cos }
});
const game = instance.exports;
for (const dt of [1 / 120, 1 / 60, 1 / 30, 0.035]) {
    game.start_bot();
    let steps = 0;
    while (game.running_bot() && steps++ < 20000) game.step(dt);
    assert.equal(game.bot_result(), 1);
    assert.equal(game.count(), 392);
    assert.equal(game.cut_count(), game.count());
    console.log("PASS dt=" + dt + ": " + game.cut_count() + "/" + game.count());
}
