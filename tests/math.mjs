import assert from 'node:assert/strict';
import {mkdtempSync, readFileSync, writeFileSync, rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {spawnSync} from 'node:child_process';
import {renderMath} from '../tools/math.mjs';

const result = await renderMath(String.raw`\frac{1}{\sqrt{x^2+1}}`,{display:true});
assert.match(result.svg, /<svg/);
assert.ok(result.ascent > 1 && result.descent > 0);
const rects = [...result.paths.matchAll(/(-?\d+) (-?\d+) m (-?\d+) (-?\d+) l (-?\d+) (-?\d+) l (-?\d+) (-?\d+) l h f/g)];
assert.ok(rects.length >= 2);
for (const [,x,y,u,v,a,b,c,d] of rects) {
  assert.equal(y,v); assert.equal(u,a);
  assert.equal(b,d); assert.equal(x,c);
}
await assert.rejects(renderMath(String.raw`\undefinedCommand`));
const dir = mkdtempSync(join(tmpdir(),'typiset math '));
const run = (args,ok=true,env=process.env) => {
  const r = spawnSync(process.argv[2],args,{env,encoding:'utf8'});
  assert.equal(r.status,ok?0:1,r.stderr);
  return r.stderr;
};
try {
  const doc=join(dir,'paper.typs'), pdf=join(dir,'paper.pdf');
  run(['build','examples/math.md',doc,'--script','examples/math.js']);
  const data=readFileSync(doc);
  assert.equal(data.readUInt32LE(4),3);
  for (const size of ['595x842','320x600']) {
    run(['export',doc,pdf,'--target',size,'--format','pdf'],true,{...process.env,PATH:''});
    const output=readFileSync(pdf,'latin1');
    assert.ok(output.includes(' cm\n'));
    assert.ok(output.includes('\\(4\\)'));
    assert.ok(!output.includes('\\frac'));
  }
  const bad=join(dir,'error.md');
  for(const [source,re] of [
    [String.raw`$\unknownCmd$`,/Undefined control sequence/],
    [String.raw`See \eqref{missing}`,/Unknown equation/],
    [String.raw`$$x\label{a}$$
$$y\label{a}$$`,/Duplicate equation/],
    ['$$x',/unclosed display/]
  ]){
    writeFileSync(bad,source);
    assert.match(run(['build',bad,doc],false),re);
    assert.deepEqual(readFileSync(doc),data);
  }
} finally { rmSync(dir,{recursive:true,force:true}); }
