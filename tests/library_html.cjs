// CHROMIUM=/usr/bin/chromium node tests/library_html.cjs build/typiset
const {chromium} = require("playwright");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const {execFileSync} = require("node:child_process");

async function test() {
    const tmp = fs.mkdtempSync(path.join(require("node:os").tmpdir(), "typiset-library-"));
    const browser = await chromium.launch({executablePath: process.env.CHROMIUM});
    const run = (...args) => execFileSync(path.resolve(process.argv[2]), args, {cwd:tmp, encoding:"utf8"});
    try {
        for (let id of ["A","B"]) {
            fs.writeFileSync(path.join(tmp,id+".md"),"# Test\n\nShared text $x$ here.\n\nOther paragraph.");
            run("build",id+".md",id+".typs","--document-id",id,"--revision","1");
        }
        run("merge","lib","A.typs","B.typs");
        run("library","lib","reader.html");
        run("read","lib","topic","Shared","--target","420x600","--html","query.html");
        const query = fs.readFileSync(path.join(tmp,"query.html"),"utf8");
        assert.match(query,/Shared text <svg.*<\/svg> here\./);
        assert(!query.includes("\x01"));
        const page = await browser.newPage({viewport:{width:385,height:720}});
        const errors = [];
        page.on("pageerror",e=>errors.push(e.message));
        page.setDefaultTimeout(4000);
        const url = "http://localhost/reader.html";
        await page.route(url, route=>route.fulfill({path:path.join(tmp,"reader.html"),contentType:"text/html"}));
        await page.goto(url);
        assert.deepEqual(errors,[]);
        assert.equal(await page.locator("svg path").count() > 0,true);
        page.once("dialog",d=>d.accept("Study"));
        await page.click("#create");
        assert.equal(await page.inputValue("#shelf"),"custom0");
        await page.reload();
        assert.equal(await page.inputValue("#shelf"),"custom0");
        await page.selectOption("#shelf","all");
        await page.click("#favorite");
        await page.fill("#query","shared");
        assert.equal(await page.locator("section:visible").count(),2);
        await page.selectOption("#shelf","star");
        assert.equal(await page.locator("section:visible").count(),1);
        await page.selectOption("#shelf","1");
        const section = page.locator("section:visible");
        await section.locator("summary").click();
        await section.locator("textarea").fill("review");
        await page.getByText("加入选段").click();
        await page.reload();
        await page.selectOption("#shelf","notes");
        await section.locator("summary").click();
        assert.equal(await section.locator("textarea").inputValue(),"review");
        const result = page.waitForEvent("download");
        await page.click("#download");
        await (await result).saveAs(path.join(tmp,"plan"));
        run("publish","lib","plan","edition","reader","1");
        assert.equal(run("search","edition","Shared").trim().split("\n").length,1);
        assert.equal(run("search","edition","Other"),"");
        assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth));
        assert.deepEqual(errors,[]);
    } finally {
        await browser.close();
        fs.rmSync(tmp,{recursive:true,force:true});
    }
}
test().catch(e=>{console.error(e);process.exitCode=1});
