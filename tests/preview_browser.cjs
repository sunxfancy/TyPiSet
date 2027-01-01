// Run with playwright-core on NODE_PATH and a local Chrome executable.
const assert = require('node:assert/strict');
const {spawn} = require('node:child_process');
const {once} = require('node:events');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {chromium} = require('playwright-core');

async function test() {
  const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'typiset-'));
  const file = path.join(directory, 'book.md');
  const source = Array.from({length:240}, (_, i) => 'Paragraph ' + i + ' with words.').join('\n\n');
  fs.writeFileSync(file, source);
  const server = spawn(process.argv[2], ['preview', file, '--target', '420x600'],
                       {stdio:['ignore', 'pipe', 'inherit']});
  let browser;
  try {
    const [message] = await once(server.stdout, 'data', {signal:AbortSignal.timeout(15000)});
    browser = await chromium.launch({executablePath:process.argv[3]});
    const page = await browser.newPage({viewport:{width:900, height:640}});
    await page.goto(message.toString().trim());
    await page.waitForSelector('canvas');
    await page.evaluate(() => {
      const reader = document.querySelector('main');
      reader.scrollTop = reader.children[2].offsetTop + 140;
    });
    await page.waitForSelector('section:nth-child(3) canvas');
    await page.evaluate(() => {
      window.original = document.querySelector('section:nth-child(3) canvas');
    });
    const check = async (text, revision, number, reused) => {
      fs.writeFileSync(file, text);
      await page.waitForFunction(n => document.querySelector('output').textContent ===
                                     'Live · revision ' + n, revision);
      const selector = 'section:nth-child(' + number + ') canvas';
      await page.waitForSelector(selector);
      const position = await page.$eval(selector, canvas => {
        const reader = document.querySelector('main');
        return [reader.scrollTop - canvas.parentNode.offsetTop, canvas === window.original];
      });
      assert.deepEqual(position, [140, reused]);
    };
    const edited = source.replace('Paragraph 0 ', 'Changed 0 ');
    await check(edited, 2, 3, true);
    // The selected target fits 24 single-line paragraphs per page.
    const extended = 'More text.\n\n'.repeat(24) + edited;
    await check(extended, 3, 4, true);
    await check(extended.replaceAll('Paragraph', 'Changed'), 4, 4, false);
    await check('Short.', 5, 1, false);

    // Navigate by source position, even when the paragraphs are identical.
    fs.writeFileSync(file, 'Repeated.\n\nRepeated.');
    await page.waitForFunction(() => document.querySelector('output').textContent.endsWith('revision 6'));
    await page.click('#toggle');
    await page.fill('input', '3');
    await page.click('form button');
    await page.waitForSelector('section.selected');
    assert.equal(await page.$eval('textarea', el => el.selectionStart), 11);
    const point = await page.evaluate(async () => {
      const data = await (await fetch('/source', {headers:{'X-TyPiSet':'preview'}})).json();
      const [, index, x, y, size] = data.rows[0];
      const box = document.querySelector('main').children[index].getBoundingClientRect();
      return [box.left + (x + 4) * box.width / 420, box.top + (y - size / 2) * box.height / 600];
    });
    await page.mouse.click(...point);
    await page.waitForFunction(() => document.querySelector('#selection').textContent === 'Line 1 · Page 1');
    assert.equal(await page.$eval('textarea', el => el.selectionStart), 0);
    fs.writeFileSync(file, 'invalid\x01');
    await page.waitForSelector('output.error');
    assert.match(await page.textContent('output'), /book\.md:1:8.*reserved input character.*Hint:/);
    assert.equal(await page.inputValue('textarea'), 'Repeated.\n\nRepeated.');
    fs.writeFileSync(file, 'Recovered.');
    await page.waitForFunction(() => document.querySelector('textarea').value === 'Recovered.');
    assert.equal(await page.locator('output.error').count(), 0);
  } finally {
    server.kill();
    if (browser) await browser.close();
    fs.rmSync(directory, {recursive:true, force:true});
  }
}

test().catch(error => { console.error(error); process.exitCode = 1; });
