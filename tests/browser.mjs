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
    await page.waitForFunction(() => window.experiment && document.querySelector("#status").textContent.includes("1176"));
    const backend = await page.locator("#backend").textContent();
    assert.match(backend, /WebAssembly \/ WebGL 2/, "WebGL 2 must work in CI");
    await page.locator("#sound").click();
    const initialX = await page.evaluate(() => window.experiment.player_x());
    await page.keyboard.down("ArrowRight");
    await page.waitForFunction(x => window.experiment.player_x() > x + 410, initialX);
    assert.ok(await page.evaluate(() => window.experiment.camera_x() > 0));
    assert.equal(await page.evaluate(() => window.experiment.cut_count()), 0);
    await page.keyboard.down("KeyA");
    await page.waitForFunction(() => window.experiment.move_direction() === -1);
    // New key wins; repeated keydown cannot steal priority.
    await page.keyboard.down("ArrowRight");
    assert.equal(await page.evaluate(() => window.experiment.move_direction()), -1);
    await page.keyboard.up("KeyA");
    await page.waitForFunction(() => window.experiment.move_direction() === 1);
    await page.keyboard.up("ArrowRight");
    await page.waitForFunction(() => window.experiment.move_direction() === 0);
    await page.keyboard.down("KeyA");
    await page.keyboard.down("KeyD");
    await page.waitForFunction(() => window.experiment.move_direction() === 1);
    await page.keyboard.up("KeyD");
    await page.waitForFunction(() => window.experiment.move_direction() === -1);
    await page.keyboard.up("KeyA");
    await page.locator("#reset").click();
    await page.keyboard.down("ArrowRight");
    await page.keyboard.down("Space");
    await page.waitForFunction(() => window.experiment.cut_count() > 0);
    await page.keyboard.up("Space");
    await page.keyboard.up("ArrowRight");
    const box = await page.locator("#game").boundingBox();
    assert.ok(box);
    const jumpX=await page.evaluate(() => window.experiment.player_x());
    await page.keyboard.down("KeyD");
    await page.keyboard.down("ArrowUp");
    await page.waitForFunction(x => window.experiment.player_y() < 400 && window.experiment.player_x()>x+50,jumpX);
    assert.equal(await page.evaluate(() => window.experiment.saw_direction()),0,"Initial Up must keep saw horizontal");
    await page.keyboard.down("ArrowUp");
    assert.equal(await page.evaluate(() => window.experiment.saw_direction()),0,"Key repeat must not aim upward");
    await page.keyboard.up("ArrowUp");
    await page.keyboard.down("Space");
    await page.keyboard.down("ArrowUp");
    await page.waitForFunction(() => window.experiment.saw_direction() === -1 && window.experiment.active());
    assert.equal(await page.evaluate(() => window.experiment.move_direction()),1);
    await page.keyboard.up("KeyD");
    await page.keyboard.up("ArrowUp");
    await page.waitForFunction(() => window.experiment.saw_direction() === 0);
    await page.keyboard.down("KeyW");
    await page.waitForFunction(() => window.experiment.saw_direction() === -1);
    await page.waitForFunction(() => window.experiment.on_ground() && window.experiment.saw_direction() === 0);
    await page.keyboard.up("KeyW");
    await page.keyboard.up("Space");
    await page.locator("#reset").click();
    assert.equal(await page.evaluate(() => window.experiment.cut_count()), 0);
    assert.equal(await page.evaluate(() => window.experiment.camera_x()), 0);
    // Exercise actual multi-touch controls on a mobile viewport.
    const mobile = await browser.newPage({ viewport: { width: 390, height: 844 }, isMobile: true, hasTouch: true });
    mobile.on("pageerror", error => errors.push(error.message));
    await mobile.goto("http://127.0.0.1:" + server.address().port);
    await mobile.waitForFunction(() => window.experiment);
    await mobile.locator("#sound").tap();
    const cdp = await mobile.context().newCDPSession(mobile);
    const r = await mobile.locator("#right").boundingBox();
    const s = await mobile.locator("#saw").boundingBox();
    const rightPoint = { x: r.x + r.width / 2, y: r.y + r.height / 2, id: 1 };
    const sawPoint = { x: s.x + s.width / 2, y: s.y + s.height / 2, id: 2 };
    await cdp.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [rightPoint] });
    await mobile.waitForFunction(() => window.experiment.player_x() > 200);
    await cdp.send("Input.dispatchTouchEvent", { type: "touchStart", touchPoints: [rightPoint, sawPoint] });
    await mobile.waitForFunction(() => window.experiment.cut_count() > 0);
    await cdp.send("Input.dispatchTouchEvent", { type: "touchEnd", touchPoints: [] });
    await mobile.close();
    await page.locator("#bot").click();
    const result = await page.evaluate(() => {
        const game = window.experiment;
        for (let i = 0; i < 20000 && game.running_bot(); ++i) game.step(1 / 60);
        return { result: game.bot_result(), cut: game.cut_count(), total: game.count() };
    });
    assert.equal(result.result, 1);
    assert.equal(result.cut, result.total);
    await page.waitForFunction(() => document.querySelector("#status").textContent.includes("Bot test passed"));
    const renderError = await page.evaluate(() => document.querySelector("#game").getContext("webgl2").getError());
    assert.equal(renderError, 0, "WebGL error");
    assert.deepEqual(errors, [], "Browser errors");
    console.log("PASS: WebAssembly, WebGL 2, keyboard rollover, multi-touch, diagonal jumping, scrolling, reset, bot");
} finally {
    await browser?.close();
    await new Promise(resolve => server.close(resolve));
}
