// Run with Playwright installed after building typiset and the paper example.
// node tests/reading_html.cjs build/typiset build/paper.typs
const { chromium } = require("playwright");
const { execFileSync } = require("node:child_process");
const assert = require("node:assert/strict");

async function testReader() {
    const [exe, book] = process.argv.slice(2);
    const fs = require("node:fs");
    const path = require("node:path");
    const dir = fs.mkdtempSync(path.join(require("node:os").tmpdir(), "typiset-"));
    const file = path.join(dir, "reader.html");
    const browser = await chromium.launch({ executablePath: process.env.CHROMIUM });
    try {
        const exportReader = width => execFileSync(exe, [
            "read", book, "topic", "the", "--target", width + "x600", "--html", file
        ]);
        exportReader(320);
        const page = await browser.newPage({ viewport: { width: 600, height: 360 } });
        const url = "http://localhost/reader.html";
        await page.route(url, route => route.fulfill({ path: file, contentType: "text/html" }));
        await page.goto(url);
        const state = () => page.evaluate(() => JSON.parse(localStorage.getItem(localStorage.key(0))));
        await page.mouse.wheel(0, 350);
        await page.waitForFunction(() => localStorage.length > 0);
        const saved = (await state()).position;
        assert.ok(saved.byte >= 0);
        exportReader(410);
        await page.reload();
        assert.equal(await page.locator("output").textContent(), "已恢复阅读位置");
        const line = await page.locator(".selected").evaluate(el => ({ ...el.dataset }));
        assert.equal(line.node, saved.node);
        assert.ok(+line.start <= saved.byte && saved.byte < +line.end);
        await page.selectOption("#depth", "block");
        assert.equal((await state()).position.byte, undefined);
        await page.selectOption("#depth", "revision");
        assert.equal((await state()).position.node, undefined);
        await page.click("button");
        assert.equal((await state()).position, null);
        await page.selectOption("#depth", "off");
        await page.reload();
        assert.equal(await page.inputValue("#depth"), "off");
        const manuscript = path.join(dir, "lines.md");
        const compiled = path.join(dir, "lines.typs");
        fs.writeFileSync(manuscript, "# Intro\r\n\r\nAlpha first\r\nBeta second\r\n");
        execFileSync(exe, ["build", manuscript, compiled, "--trace", "source"]);
        const traced = level => execFileSync(exe, [
            "read", compiled, "topic", "Alpha", "--target", "600x480", "--html", file,
            "--trace", level
        ]);
        traced("source");
        await page.evaluate(() => localStorage.clear());
        await page.reload();
        const body = page.locator("[data-doc]").first();
        await body.click({ position: { x: 5, y: 14 } });
        assert.match(await page.locator("aside").textContent(), /Intro.*lines.md:3/);
        const x = await body.evaluate(el => {
            const r = document.createRange();
            r.setStart(el.firstChild, el.textContent.indexOf("Beta") + 1);
            r.collapse(true);
            return r.getBoundingClientRect().left - el.getBoundingClientRect().left;
        });
        await body.click({ position: { x, y: 14 } });
        assert.match(await page.locator("aside").textContent(), /lines.md:4/);
        assert.equal((await state()).position.line, 4);
        await page.selectOption("#inspect", "section");
        assert.doesNotMatch(await page.locator("aside").textContent(), /lines.md|UTF-8/);
        await page.selectOption("#depth", "section");
        assert.ok((await state()).position.section);
        assert.equal((await state()).position.node, undefined);
        for (const level of ["revision", "section", "block", "line"]) {
            traced(level);
            const html = fs.readFileSync(file, "utf8");
            assert.doesNotMatch(html, /lines.md|data-map=/);
            if (level !== "line") assert.doesNotMatch(html, /data-start=/);
            if (["revision", "section"].includes(level)) assert.doesNotMatch(html, /data-node=/);
            if (level === "revision") assert.doesNotMatch(html, /data-section=/);
        }
        fs.writeFileSync(manuscript, "@import listings\n\n:::code Example\nAlpha one\nAlpha two\n:::\n");
        execFileSync(exe, ["build", manuscript, compiled, "--trace", "source"]);
        traced("source");
        await page.evaluate(() => localStorage.clear());
        await page.reload();
        await page.locator("[data-doc]").filter({ hasText: "Alpha two" }).click();
        assert.match(await page.locator("aside").textContent(), /源码 lines.md:5/);
    } finally {
        await browser.close();
        fs.rmSync(dir, { recursive: true, force: true });
    }
}
testReader().catch(error => {
    console.error(error);
    process.exitCode = 1;
});
