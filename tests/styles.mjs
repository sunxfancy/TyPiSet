import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const exe = process.argv[2];
const dir = mkdtempSync(join(tmpdir(), 'typi styles '));
const doc = join(dir, 'paper.typs');
function run(args, ok = true) {
  const result = spawnSync(exe, args, { encoding: 'utf8' });
  assert.equal(result.status, ok ? 0 : 1, result.stderr);
  return result.stderr;
}
function build(path, ok = true) {
  return run(['build', 'examples/paper.md', doc, '--style', path,
              '--script', 'examples/build.js'], ok);
}
function render(size) {
  const pdf = join(dir, 'output.pdf');
  run(['export', doc, pdf, '--target', size, '--format', 'pdf']);
  return readFileSync(pdf, 'latin1');
}
try {
  build('examples/paper.scss');
  const original = readFileSync(doc);
  build('examples/paper.sass');
  assert.deepEqual(readFileSync(doc), original);
  assert.match(render('320x600'), /BT \/F 14 Tf 18 /);
  assert.match(render('595x842'), /BT \/F 10 Tf 42 /);
  const style = join(dir, 'custom sheet.scss');
  const module = readFileSync('examples/_layout.scss', 'utf8');
  writeFileSync(join(dir, '_layout.scss'), module);
  const source = readFileSync('examples/paper.scss', 'utf8');
  writeFileSync(style, source.replace('$unit: 2pt', '$unit: 3pt'));
  build(style);
  assert.match(render('320x600'), /BT \/F 21 Tf 27 /);
  assert.match(render('595x842'), /BT \/F 15 Tf 63 /);
  assert.match(render('360x640'), /BT \/F 12 Tf 30 /);
  const good = readFileSync(doc);
  for (const [bad, diagnostic] of [
    ['@page { size: 2px 3px; }', /invalid size/],
    ['body { color: red; }', /Expected @page/],
    [source.replace('320pt, 600pt', '595pt, 842pt'), /duplicate page profile/],
    ['@page {', /Sass compilation failed/],
  ]) {
    writeFileSync(style, bad);
    assert.match(build(style, false), diagnostic);
    assert.deepEqual(readFileSync(doc), good);
  }
} finally {
  rmSync(dir, { recursive: true, force: true });
}
