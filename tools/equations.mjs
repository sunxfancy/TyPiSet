import {readFileSync, writeFileSync} from 'node:fs';
import {renderMath} from './math.mjs';

async function convert(input) {
  if (input.startsWith('\0')) {
    const {tex, display} = JSON.parse(input.slice(1));
    return JSON.stringify(await renderMath(tex, {display}));
  }
  const labels = new Map();
  const cache = new Map();
  const blocks = [];
  let total = 0;
  for (const source of input.split('\n')) {
    const formulas = [];
    const display = source.startsWith('$$') || source.startsWith('\\[');
    let text = source;
    if (display) {
      const close = source.startsWith('$$') ? '$$' : '\\]';
      if (!source.trimEnd().endsWith(close) || source.trimEnd().length < 5)
        throw new Error('Unclosed display math');
      let number = 0;
      const tex = source.trimEnd().slice(2,-2).replace(/\\label\{([\w:.-]+)\}/g, (_, key) => {
        if (number || labels.has(key)) throw new Error('Duplicate equation label: ' + key);
        number = labels.size + 1;
        labels.set(key, number);
        return '';
      });
      formulas.push({tex, number, display});
      text = '\x01';
    } else {
      text = source.replace(/\\\$|\\\((.*?)\\\)|(?<!\\)\$(?!\s)((?:\\.|[^$\\])+?)\$/g,
        (match, a, b) => {
          if (match === '\\$') return '$';
          formulas.push({tex:a ?? b, display, number:0});
          return '\x01';
        });
      if (text.includes('\\(') || text.includes('\\)')) throw new Error('Unclosed inline math');
    }
    blocks.push({text, formulas});
  }
  const lines = [];
  for (const {text, formulas} of blocks) {
    lines.push(text.replace(/\\eqref\{([\w:.-]+)\}/g, (_, key) => {
      if (!labels.has(key)) throw new Error('Unknown equation: ' + key);
      return '(' + labels.get(key) + ')';
    }));
    for (const {tex, display, number} of formulas) {
      const key = Number(display) + tex;
      if (!cache.has(key)) cache.set(key, await renderMath(tex,{display}));
      const {width,ascent,descent,paths} = cache.get(key);
      total += paths.length;
      if (total > 12*1024*1024) throw new Error('Equation data exceeds 12 MiB');
      lines.push([Number(display),number,...[width,ascent,descent].map(n=>Math.ceil(n*1000))].join(' '), tex, paths);
    }
  }
  return lines.join('\n')+'\n';
}

try {
  writeFileSync(process.argv[3], await convert(readFileSync(process.argv[2],'utf8')), {flag:'wx'});
} catch (e) {
  console.error('TeX: ' + e.message);
  process.exitCode = 1;
}
