import assert from "node:assert/strict";
import { createServer } from "node:http";
import { readFile } from "node:fs/promises";
import { chromium } from "playwright";

const html = await readFile(new URL("../build/index.html", import.meta.url));
const server = createServer((req, res) => {
    res.writeHead(200, { "Content-Type": "text/html; charset=utf-8" });
    res.end(html);
});
await new Promise(resolve => server.listen(0, "127.0.0.1", resolve));
let browser;
try {
    browser = await chromium.launch({
        headless: true,
        args: ["--use-gl=angle", "--use-angle=swiftshader", "--enable-unsafe-swiftshader"]
    });
    const page = await browser.newPage({ viewport: { width: 800, height: 600 } });
    const errors = [];
    page.on("pageerror", error => errors.push(error.message));
    page.on("console", message => {
        if (message.type() === "error") errors.push(message.text());
    });
    await page.goto("http://127.0.0.1:" + server.address().port);
    await page.waitForFunction(() => window.experiment && document.querySelector("#status").textContent.includes("392"));
    const backend = await page.locator("#backend").textContent();
    assert.match(backend, /WebAssembly \/ WebGL 2/, "WebGL 2 must work in CI");
    await page.locator("#sound").click();
    const box = await page.locator("#game").boundingBox();
    assert.ok(box);
    await page.mouse.move(box.x + box.width * 0.88, box.y + box.height * 0.44);
    await page.mouse.down();
    await page.waitForFunction(() => window.experiment.cut_count() > 0);
    await page.mouse.up();
    await page.locator("#reset").click();
    assert.equal(await page.evaluate(() => window.experiment.cut_count()), 0);
    await page.locator("#bot").click();
    const result = await page.evaluate(() => {
        const game = window.experiment;
        for (let i = 0; i < 20000 && game.running_bot(); ++i) game.step(1 / 60);
        return { result: game.bot_result(), cut: game.cut_count(), total: game.count() };
    });
    assert.equal(result.result, 1);
    assert.equal(result.cut, result.total);
    await page.waitForFunction(() => document.querySelector("#status").textContent.includes("Bot-Test OK"));
    const renderError = await page.evaluate(() => document.querySelector("#game").getContext("webgl2").getError());
    assert.equal(renderError, 0, "WebGL error");
    assert.deepEqual(errors, [], "Browser errors");
    console.log("PASS: WebAssembly, WebGL 2, pointer interaction, reset, bot");
} finally {
    await browser?.close();
    await new Promise(resolve => server.close(resolve));
}
