import {mathjax} from '@mathjax/src/js/mathjax.js';
import {TeX} from '@mathjax/src/js/input/tex.js';
import {SVG} from '@mathjax/src/js/output/svg.js';
import {liteAdaptor} from '@mathjax/src/js/adaptors/liteAdaptor.js';
import {RegisterHTMLHandler} from '@mathjax/src/js/handlers/html.js';
import '@mathjax/src/js/input/tex/ams/AmsConfiguration.js';
import {MathJaxNewcmFont} from '@mathjax/mathjax-newcm-font/js/svg.js';

const dom = liteAdaptor();
RegisterHTMLHandler(dom);
function engine() {
  const input = new TeX({packages:['base','ams'], formatError: (_, error) => {throw error;}});
  const output = new SVG({fontData: MathJaxNewcmFont, fontCache:'none'});
  return mathjax.document('',{InputJax:input, OutputJax:output});
}

import svgpath from 'svgpath';

// Flatten MathJax's nested transforms into font units with a y-up baseline.
function outlines(root) {
  const output = [];
  function visit(node, parent) {
    const kind = dom.kind(node);
    const attr = name => dom.getAttribute(node, name);
    const matrix = parent + ' ' + (attr('transform') || '');
    if (kind === 'svg' || kind === 'g') {
      for (const child of dom.childNodes(node)) visit(child, matrix);
      return;
    }
    let d = attr('d');
    if (kind === 'rect') {
      const [x, y, w, h] = ['x','y','width','height'].map(k => Number(attr(k) || 0));
      d = 'M' + x + ' ' + y + 'h' + w + 'v' + h + 'h' + (-w) + 'Z';
    } else if (kind !== 'path') throw new Error('Unsupported equation geometry: ' + kind);
    if (d === '') return; // Invisible function application, U+2061
    const path = svgpath(d).abs().unshort().unarc().transform(matrix).round(0);
    if (path.err) throw new Error(path.err);
    path.iterate(([op, ...v], index, x, y) => {
      if (op === 'H') { op = 'L'; v.push(y); }
      if (op === 'V') { op = 'L'; v.unshift(x); }
      if (op === 'Q') {
        const [a,b,u,w] = v;
        op = 'C';
        v = [(x+2*a)/3,(y+2*b)/3,(u+2*a)/3,(w+2*b)/3,u,w];
      }
      if (!['M','L','C','Z'].includes(op)) throw new Error('Unsupported path ' + op);
      output.push(...v.map(Math.round), op === 'Z' ? 'h' : op.toLowerCase());
    });
    output.push('f');
  }
  visit(root, 'scale(1,-1)');
  return output.join(' ');
}

// All dimensions are in em units. Each conversion has independent TeX state.
export async function renderMath(tex, {display = false} = {}) {
  if (typeof tex !== 'string' || !tex.trim() || tex.length > 8192)
    throw new TypeError('Expected 1..8192 characters of TeX');
  const node = await engine().convertPromise(tex, { display });
  const svg = dom.firstChild(node);
  const [x, y, width, height] = dom.getAttribute(svg, 'viewBox').split(/\s+/).map(Number);
  const paths = outlines(svg);
  if (x !== 0 || !(width > 0 && height > 0) || !paths)
    throw new Error('Invalid or empty equation');
  return { svg: dom.outerHTML(svg), width: width/1000, ascent: Math.max(0,-y/1000),
           descent: Math.max(0,(height+y)/1000), paths };
}
