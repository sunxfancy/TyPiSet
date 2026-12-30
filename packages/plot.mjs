import {heading} from './i18n.mjs';

import {grammar} from '../tools/syntax-api.mjs';

// At odd multiples of pi/2, floating-point tan can return a huge finite
// value. Keep these poles out of automatic bounds as well as the path.
function tangent(x) {
  return Math.abs(Math.cos(x)) <= 4 * Number.EPSILON ? NaN : Math.tan(x);
}

export function createGrammar() {
  const g = grammar()
    .atom('x', x => x).atom('y', x => x).atom('t', x => x)
    .atom('pi', () => Math.PI).atom('e', () => Math.E)
    .unary('-', 3, x => -x).unary('+', 3, x => x)
    .infix('+', 1, 'left', (a, b) => a + b).infix('-', 1, 'left', (a, b) => a - b)
    .infix('*', 2, 'left', (a, b) => a * b).infix('/', 2, 'left', (a, b) => a / b)
    .infix('^', 3, 'right', Math.pow).infix('%', 2, 'left', (a, b) => a % b);
  for (const name of ['sin', 'cos', 'tan', 'exp', 'log', 'sqrt', 'abs', 'log10',
                      'sinh', 'cosh', 'tanh', 'asin', 'acos', 'atan', 'floor',
                      'ceil', 'round', 'sign'])
    g.call(name, 1, name === 'tan' ? tangent : Math[name] || (x => Math.sign(x)));
  g.call('min', 2, Math.min).call('max', 2, Math.max).call('atan2', 2, Math.atan2)
    .call('pow', 2, Math.pow).call('hypot', 2, Math.hypot);
  return g;
}

const {expression} = createGrammar();

function bounds(s) {
  const fields = s.split('..');
  if (fields.length !== 2 || fields.some(t => !t.trim())) throw Error('Expected min..max');
  const [a, b] = fields.map(t => expression(t)(NaN));
  if (!(a < b) || !Number.isFinite(b - a)) throw Error('Expected increasing finite limits');
  return [a, b];
}

const optionLine = /^(coordinates|from|data|smooth|const|constant|jump|comb|polar|smith|mesh|quiver|area|closed|hist|histogram|boxplot|stacked|tieline|patch|matrix|image|log|ticks|legend|mark|markers|style|linestyle|colour|color|cycle|error|annotate|fit|clip|axis|y2|y2label|break|xlabel|ylabel|zlabel|group|type|graphic|file|expression|symbolic|colormap|colourmap|colorbar|colourbar|scale|width|height)\b/;

function isLegacyPlot(form, title, body) {
  const source = (form === 'line' ? title : body).trim();
  if (!source) return true;
  return source.split(/\n+/).every(line => {
    const s = line.trim();
    if (!s) return true;
    if (/^(xlabel|ylabel)\s*:/.test(s) || /^[xy]\s*:/.test(s) || /^exclude\s*:/.test(s)) return true;
    return !optionLine.test(s);
  });
}

function parseLegacy({form, title, body, reference, locale}, n) {
  const ranges = {}, curves = [], labels = {};
  for (const s of (form === 'line' ? title : body).split(/\n+/)) {
    const line = s.trim();
    if (!line) continue;
    const axis = /^(xlabel|ylabel)\s*:\s*(.+)$/.exec(line);
    if (axis) {
      if (labels[axis[1]]) throw Error('Duplicate axis label');
      if (axis[2].length > 48) throw Error('Axis label too long');
      labels[axis[1]] = axis[2];
      continue;
    }
    const m = /^([xy])\s*:\s*(.+)$/.exec(line);
    const exclude = /^exclude\s*:\s*(.*)$/.exec(line);
    if (exclude) {
      const curve = curves[curves.length - 1];
      if (!curve || curve.breaks) throw Error('Use one exclude list after a function');
      const fields = exclude[1].split(',');
      if (fields.length > 32 || fields.some(t => !t.trim())) throw Error('Expected 1 to 32 exclusions');
      curve.breaks = fields.map(t => expression(t.trim())(NaN));
      if (new Set(curve.breaks).size !== fields.length) throw Error('Duplicate exclusion');
    } else if (m) {
      if (ranges[m[1]]) throw Error('Duplicate axis range');
      ranges[m[1]] = bounds(m[2]);
    } else {
      const source = line.replace(/^(?:y|f\(x\))\s*=\s*/, '');
      curves.push({source, fn: expression(source)});
    }
  }
  if (!curves.length || curves.length > 2) throw Error('Expected one or two functions');
  const [a, b] = ranges.x || [-5, 5], steps = 192;
  const values = [];
  for (const c of curves) {
    const breaks = c.breaks || [];
    if (breaks.some(x => !(a <= x && x <= b))) throw Error('Exclusion outside plot domain');
    c.at = i => i === steps ? b : a + (b - a) * (i / steps);
    c.samples = Array.from({length: steps + 1}, (_, i) => {
      const x = c.at(i);
      return breaks.includes(x) ? NaN : c.fn(x);
    });
    const valid = c.samples.filter(Number.isFinite);
    if (!valid.length) throw Error('Function undefined on this domain');
    values.push(...valid);
  }
  let [lo, hi] = ranges.y || [Math.min(...values), Math.max(...values)];
  if (lo === hi) {
    lo -= 1;
    hi += 1;
  }
  if (!Number.isFinite(hi - lo) || hi <= lo) throw Error('Set a finite y range');
  const X = i => Math.round(48 + 332 * i / steps), Y = v => Math.round(182 - 148 * ((v - lo) / (hi - lo)));
  const fmt = v => String(Number(v.toPrecision(4)));
  const d = [];
  for (let i = 0; i <= 4; i++) {
    const x = X(i * steps / 4), y = 182 - 37 * i;
    d.push(['grid', x, 34, x, 182], ['grid', 48, y, 380, y],
      ['text', x, 195, 40, fmt(a + (b - a) * i / 4)], ['text', 22, y, 41, fmt(lo + (hi - lo) * i / 4)]);
  }
  if (lo <= 0 && hi >= 0) d.push(['line', 48, Y(0), 380, Y(0)]);
  if (a <= 0 && b >= 0) {
    const x = X(-a / (b - a) * steps);
    d.push(['line', x, 34, x, 182]);
  }
  if (labels.xlabel) d.push(['text', 214, 210, 160, labels.xlabel]);
  if (labels.ylabel) d.push(['text', 118, 22, 70, labels.ylabel]);
  for (const [j, c] of curves.entries()) {
    const offset = 42 + 180 * j;
    d.push(['text', offset + 90, 12, curves.length === 1 ? 175 : 147, c.source]);
    for (let k = 0; k < 3; k++) if (!j || k !== 1) d.push(['line', offset - 15 + k * 9, 12, offset - 6 + k * 9, 12]);
    let drawn = 0, chain = [];
    function flush() {
      for (let start = 0; start + 1 < chain.length;) {
        let end = start + 1;
        for (let j = start + 2; j < chain.length && j <= start + 16; j++) {
          const [x0, y0] = chain[start], [x1, y1] = chain[j];
          const slope = (y1 - y0) / (x1 - x0);
          if (chain.slice(start + 1, j).some(([x, y]) => Math.abs(y - y0 - slope * (x - x0)) > .4)) break;
          end = j;
        }
        d.push(['line', ...chain[start].map(Math.round), ...chain[end].map(Math.round)]);
        start = end;
      }
      chain = [];
    }
    function segment(left, right, v, w, depth) {
      if (!Number.isFinite(v) || !Number.isFinite(w) || Math.min(v, w) > hi || Math.max(v, w) < lo) {
        flush();
        return;
      }
      const center = (left + right) / 2, mid = c.fn(c.at(center));
      if (!Number.isFinite(mid)) {
        flush();
        return;
      }
      if (Math.abs(mid - (v / 2 + w / 2)) > (hi - lo) / 296) {
        if (depth === 0) {
          flush();
          return;
        }
        segment(left, center, v, mid, depth - 1);
        segment(center, right, mid, w, depth - 1);
        return;
      }
      const point = (t, z) => {
        const value = Math.max(lo, Math.min(hi, z));
        const f = z === value ? t : (value - v) / (w - v);
        return [48 + 332 * ((left + (right - left) * f) / steps), 182 - 148 * ((value - lo) / (hi - lo))];
      };
      if (!chain.length) chain.push(point(0, v));
      chain.push(point(1, w));
      if (w < lo || w > hi) flush();
      drawn++;
    }
    for (let i = 1; i <= steps; i++) {
      if ((j && i % 6 >= 4) || c.breaks?.some(x => c.at(i - 1) <= x && x <= c.at(i))) {
        flush();
        continue;
      }
      segment(i - 1, i, c.samples[i - 1], c.samples[i], 5);
    }
    flush();
    if (!drawn) throw Error('No visible curve in this range');
  }
  return [n.heading(heading(locale, reference, form !== 'line' ? title : '')),
          n.drawing(400, labels.xlabel ? 220 : 208, d)];
}

function clipLabel(text) {
  const value = String(text);
  return value.length <= 128 ? value : value.slice(0, 128);
}

function clampInt(value, lo, hi) {
  const n = Math.round(Number(value));
  if (!Number.isFinite(n)) return null;
  return Math.max(lo, Math.min(hi, n));
}

function push(draw, item) {
  if (draw.length >= 512) return;
  if (item[0] === 'text') {
    item[4] = clipLabel(item[4]);
    if (!item[4]) return;
    item[1] = clampInt(item[1], 0, 2000);
    item[2] = clampInt(item[2], 0, 2000);
    item[3] = clampInt(item[3], 1, 2000);
    if (item[1] === null || item[2] === null || item[3] === null) return;
  } else if (item[0] === 'rgbfill' || item[0] === 'rgbline') {
    for (let i = 1; i <= 4; i++) {
      item[i] = clampInt(item[i], 0, 2000);
      if (item[i] === null) return;
    }
    if (typeof item[5] !== 'string' || !item[5]) return;
  } else {
    for (let i = 1; i < item.length; i++) {
      item[i] = clampInt(item[i], 0, 2000);
      if (item[i] === null) return;
    }
    if (item[0] === 'arrow' && (item[1] !== item[3] || item[4] <= item[2])) return;
  }
  draw.push(item);
}

function numeric(token) {
  const value = Number(token);
  if (!/^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(token) || !Number.isFinite(value))
    throw Error('Expected a number: ' + token);
  return value;
}

function isNumberToken(token) {
  return /^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(String(token).trim());
}

function evalXY(source, x, y) {
  const rewritten = String(source).replace(/\by\b/g, '(' + y + ')').replace(/\bx\b/g, '(' + x + ')');
  return expression(rewritten)(x);
}

function applyExpression(points, source) {
  if (!source) return points;
  return points.map(([x, y, ...rest]) => {
    if (!Number.isFinite(y)) return [x, y, ...rest];
    const value = evalXY(source, x, y);
    return [x, value, ...rest];
  });
}

function readManuscriptFile(path) {
  if (!/^[A-Za-z0-9._/-]+$/.test(path) || path.startsWith('/') || path.includes('..') || path.includes(':'))
    throw Error('Expected a relative plot data path');
  const reader = globalThis.typisetRead || globalThis.typiset?.read;
  let text = null;
  if (typeof reader === 'function') text = reader(path);
  else if (typeof globalThis.std?.loadFile === 'function') text = globalThis.std.loadFile(path);
  if (typeof text !== 'string' || !text.trim())
    throw Error('Cannot read manuscript plot file ' + path);
  if (text.length > 1024 * 1024) throw Error('Plot data file exceeds 1 MiB');
  return text.replaceAll('\r\n', '\n').replaceAll('\r', '\n');
}

function parsePlotRows(text) {
  const rows = [];
  let header = null;
  for (const raw of text.split('\n')) {
    const line = raw.trim();
    if (!line || line.startsWith('#') || line.startsWith('%')) continue;
    const parts = line.split(/[,\s]+/).filter(Boolean);
    if (parts.length < 2) throw Error('Expected x y in plot data');
    if (!header && parts.some(part => !isNumberToken(part) && !/^nan$/i.test(part))) {
      header = parts;
      continue;
    }
    const x = isNumberToken(parts[0]) ? numeric(parts[0]) : parts[0];
    const y = /^nan$/i.test(parts[1]) ? NaN : numeric(parts[1]);
    const point = [x, y];
    if (parts[2] && isNumberToken(parts[2])) point.push(numeric(parts[2]));
    rows.push(point);
  }
  if (!rows.length) throw Error('Expected plot data rows');
  if (rows.length > 200) throw Error('Expected at most 200 coordinates');
  return {header, points: rows};
}

const namedStyles = {
  scientific: {mark: 'circle', lineStyle: 'solid', axis: 'box', cycle: false},
  marks: {mark: 'square', lineStyle: 'solid', axis: 'box'},
  dense: {mark: 'none', lineStyle: 'solid', axis: 'box'},
  report: {mark: 'diamond', lineStyle: 'dashed', axis: 'left', cycle: false},
  solid: {lineStyle: 'solid'},
  dashed: {lineStyle: 'dashed'},
  dotted: {lineStyle: 'dotted'}
};

const colourInk = {
  teal: 'line', blue: 'line', navy: 'line',
  gray: 'grid', grey: 'grid', black: 'grid',
  cyan: 'fill', green: 'fill',
  gold: 'diamond', orange: 'diamond', red: 'box', crimson: 'box'
};

const colourStroke = {
  teal: '18,107,135', blue: '29,78,216', navy: '29,78,216',
  cyan: '8,145,178', green: '22,163,74', crimson: '185,28,28', red: '220,38,38'
};

function parseCoordList(text) {
  const points = [];
  const source = text.replace(/^\s*coordinates\s*:?\s*/, '');
  const re = /\(\s*([^,]+)\s*,\s*([^,\)]+)(?:\s*,\s*([^)]+))?\)|((?:[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?)|[A-Za-z][\w.-]*)\s*[, ]\s*([+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?|nan)/gi;
  let m;
  while ((m = re.exec(source))) {
    const xs = (m[1] ?? m[4]).trim(), ys = (m[2] ?? m[5]).trim();
    const x = isNumberToken(xs) ? numeric(xs) : xs;
    const y = /^nan$/i.test(ys) ? NaN : (isNumberToken(ys) ? numeric(ys) : ys.trim());
    const point = [x, y];
    if (m[3] && isNumberToken(m[3].trim())) point.push(numeric(m[3].trim()));
    points.push(point);
  }
  if (!points.length) throw Error('Expected a coordinate list');
  if (points.length > 200) throw Error('Expected at most 200 coordinates');
  return points;
}

function symbolize(points, names) {
  const cats = names ? names.slice() : [];
  return points.map(([x, y]) => {
    if (typeof x === 'number') return [x, y];
    let index = cats.indexOf(x);
    if (index < 0) {
      cats.push(x);
      index = cats.length - 1;
    }
    return [index, y, x];
  });
}

function symbolizeY(points, names) {
  const cats = names ? names.slice() : [];
  return points.map(([x, y]) => {
    if (typeof y === 'number') return [x, y];
    let index = cats.indexOf(y);
    if (index < 0) {
      cats.push(y);
      index = cats.length - 1;
    }
    return [x, index, y];
  });
}

function logTicks(min, max) {
  const ticks = [];
  const lo = Math.floor(Math.log10(Math.max(min, 1e-12)));
  const hi = Math.ceil(Math.log10(Math.max(max, 1e-12)));
  for (let exp = lo; exp <= hi; exp++) {
    for (const mant of [1, 2, 5]) {
      const value = Number((mant * 10 ** exp).toPrecision(10));
      if (value >= min * 0.999 && value <= max * 1.001) ticks.push(value);
    }
  }
  return ticks.length ? ticks : [min, max];
}

function niceTicks(min, max, count = 4) {
  if (min === max) {
    min -= 1;
    max += 1;
  }
  const rough = (max - min) / count;
  const unit = 10 ** Math.floor(Math.log10(Math.abs(rough) || 1));
  const step = unit * [1, 2, 2.5, 5, 10].find(factor => factor * unit >= rough);
  const low = Math.floor(min / step) * step;
  const high = Math.ceil(max / step) * step;
  const ticks = [];
  for (let v = low; v <= high + step / 2; v += step) ticks.push(Number(v.toPrecision(10)));
  return {low, high, ticks, step};
}

function dashLine(draw, x0, y0, x1, y1, style, ink = 'line', strokeRgb = null) {
  x0 = Math.round(x0); y0 = Math.round(y0); x1 = Math.round(x1); y1 = Math.round(y1);
  const op = ink === 'grid' ? 'grid' : 'line';
  const seg = (ax, ay, bx, by) => {
    if (strokeRgb) push(draw, ['rgbline', ax, ay, bx, by, strokeRgb]);
    else push(draw, [op, ax, ay, bx, by]);
  };
  if (style === 'solid' || !style) {
    seg(x0, y0, x1, y1);
    if (ink === 'fill' || ink === 'box' || ink === 'diamond') {
      const mx = Math.round((x0 + x1) / 2), my = Math.round((y0 + y1) / 2);
      if (ink === 'diamond') push(draw, ['diamond', mx - 3, my - 3, mx + 3, my + 3]);
      else push(draw, [ink, mx - 2, my - 2, mx + 2, my + 2]);
    }
    return;
  }
  const dx = x1 - x0, dy = y1 - y0;
  const len = Math.hypot(dx, dy) || 1;
  const on = style === 'dotted' ? 2 : 6, off = style === 'dotted' ? 3 : 4;
  let dist = 0, drawing = true;
  while (dist < len && draw.length < 510) {
    const span = drawing ? on : off;
    const next = Math.min(len, dist + span);
    if (drawing) {
      const a = dist / len, b = next / len;
      seg(Math.round(x0 + dx * a), Math.round(y0 + dy * a),
          Math.round(x0 + dx * b), Math.round(y0 + dy * b));
    }
    dist = next;
    drawing = !drawing;
  }
}

function catmullRom(points, samples = 6) {
  if (points.length < 3) return points;
  const dense = [];
  const at = i => points[Math.max(0, Math.min(points.length - 1, i))];
  for (let i = 0; i < points.length - 1; i++) {
    const p0 = at(i - 1), p1 = at(i), p2 = at(i + 1), p3 = at(i + 2);
    if (![p0, p1, p2, p3].every(p => p && Number.isFinite(p[0]) && Number.isFinite(p[1]))) {
      dense.push(p1);
      continue;
    }
    for (let s = 0; s < samples; s++) {
      const t = s / samples, t2 = t * t, t3 = t2 * t;
      dense.push([
        0.5 * ((2 * p1[0]) + (-p0[0] + p2[0]) * t + (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * t2 + (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * t3),
        0.5 * ((2 * p1[1]) + (-p0[1] + p2[1]) * t + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * t2 + (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * t3)
      ]);
    }
  }
  dense.push(points.at(-1));
  return dense;
}

function heatColor(t) {
  const u = Math.max(0, Math.min(1, t));
  const r = Math.round(32 + 200 * u);
  const g = Math.round(70 + 150 * Math.pow(u, 0.65));
  const b = Math.round(210 - 170 * u);
  return [r, g, b];
}

function colorCell(draw, x0, y0, x1, y1, density) {
  const left = Math.round(Math.min(x0, x1)), right = Math.round(Math.max(x0, x1));
  const top = Math.round(Math.min(y0, y1)), bot = Math.round(Math.max(y0, y1));
  const [r, g, b] = heatColor(density);
  push(draw, ['rgbfill', left, top, Math.max(left + 1, right), Math.max(top + 1, bot), `${r},${g},${b}`]);
}

function shadeCell(draw, x0, y0, x1, y1, density) {
  colorCell(draw, x0, y0, x1, y1, density);
}

function marker(draw, x, y, kind, r = 3) {
  x = Math.round(x); y = Math.round(y);
  if (kind === 'none') return;
  if (kind === 'square' || kind === 'box') push(draw, ['box', x - r, y - r, x + r, y + r]);
  else if (kind === 'diamond') push(draw, ['diamond', x - r, y - r, x + r, y + r]);
  else if (kind === 'dot') push(draw, ['circle', x - 1, y - 1, x + 1, y + 1]);
  else push(draw, ['circle', x - r, y - r, x + r, y + r]);
}

function hatch(draw, x0, y0, x1, y1, density) {
  const left = Math.round(Math.min(x0, x1)), right = Math.round(Math.max(x0, x1));
  const top = Math.round(Math.min(y0, y1)), bot = Math.round(Math.max(y0, y1));
  push(draw, ['box', left, top, Math.max(left + 1, right), Math.max(top + 1, bot)]);
  const step = density > 0.66 ? 4 : density > 0.33 ? 7 : 11;
  for (let x = left; x <= right && draw.length < 500; x += step)
    push(draw, ['line', x, top, Math.min(right, x + (bot - top)), bot]);
}

function interpY(points, x) {
  for (let k = 1; k < points.length; k++) {
    const [xa, ya] = points[k - 1], [xb, yb] = points[k];
    if ((xa - x) * (xb - x) <= 0 && xa !== xb)
      return ya + (yb - ya) * (x - xa) / (xb - xa);
  }
  return points[0][1];
}

function polyFill(draw, points, baseline, clipL = -Infinity, clipR = Infinity) {
  if (points.length < 2) return;
  const xs = points.map(p => p[0]);
  const minX = Math.max(clipL, Math.min(...xs)), maxX = Math.min(clipR, Math.max(...xs));
  if (minX >= maxX) return;
  const steps = Math.min(48, Math.max(8, Math.round(maxX - minX)));
  for (let i = 0; i < steps && draw.length < 500; i++) {
    const x = minX + (maxX - minX) * (i + 0.5) / steps;
    const y = interpY(points, x);
    const top = Math.round(Math.min(y, baseline)), bot = Math.round(Math.max(y, baseline));
    if (bot > top) push(draw, ['fill', Math.round(x), top, Math.round(x) + 1, bot]);
  }
}

function polyFillBetween(draw, topPoints, bottomPoints) {
  if (topPoints.length < 2 || bottomPoints.length < 2) return;
  const xs = topPoints.map(p => p[0]);
  const minX = Math.min(...xs), maxX = Math.max(...xs);
  const steps = Math.min(48, Math.max(8, Math.round(maxX - minX)));
  for (let i = 0; i < steps && draw.length < 500; i++) {
    const x = minX + (maxX - minX) * (i + 0.5) / steps;
    const yTop = interpY(topPoints, x);
    const yBot = interpY(bottomPoints, x);
    const top = Math.round(Math.min(yTop, yBot)), bot = Math.round(Math.max(yTop, yBot));
    if (bot > top) push(draw, ['fill', Math.round(x), top, Math.round(x) + 1, bot]);
  }
}

function hatchFillBand(draw, points, baseline, clipL, clipR) {
  if (points.length < 2) return;
  const minX = Math.max(clipL, Math.min(...points.map(p => p[0])));
  const maxX = Math.min(clipR, Math.max(...points.map(p => p[0])));
  for (let x = minX; x <= maxX && draw.length < 500; x += 10) {
    const y = interpY(points, x);
    const top = Math.round(Math.min(y, baseline)), bot = Math.round(Math.max(y, baseline));
    if (bot > top) {
      const endX = Math.min(maxX, Math.round(x) + Math.min(12, bot - top));
      push(draw, ['line', Math.round(x), bot, endX, top]);
    }
  }
}

function hatchClosedRegion(draw, points, clipL = -Infinity, clipR = Infinity, clipT = -Infinity, clipB = Infinity) {
  if (points.length < 3) return;
  const xs = points.map(p => p[0]), ys = points.map(p => p[1]);
  const minX = Math.max(clipL, Math.min(...xs)), maxX = Math.min(clipR, Math.max(...xs));
  for (let x = minX; x <= maxX && draw.length < 500; x += 9) {
    const seg = [];
    for (let k = 0; k < points.length; k++) {
      const [xa, ya] = points[k], [xb, yb] = points[(k + 1) % points.length];
      if ((xa - x) * (xb - x) <= 0 && xa !== xb) {
        const t = (x - xa) / (xb - xa);
        seg.push(ya + (yb - ya) * t);
      }
    }
    seg.sort((a, b) => a - b);
    for (let h = 0; h + 1 < seg.length; h += 2) {
      let top = Math.round(Math.min(seg[h], seg[h + 1]));
      let bot = Math.round(Math.max(seg[h], seg[h + 1]));
      top = Math.max(clipT, top);
      bot = Math.min(clipB, bot);
      if (bot > top) {
        push(draw, ['line', Math.round(x), bot, Math.round(x), top]);
      }
    }
  }
}

function polyFillClosed(draw, points, clipL = -Infinity, clipR = Infinity) {
  if (points.length < 3) return;
  const ring = points.concat([points[0]]);
  const xs = ring.map(p => p[0]);
  const minX = Math.max(clipL, Math.min(...xs)), maxX = Math.min(clipR, Math.max(...xs));
  if (minX >= maxX) return;
  const steps = Math.min(56, Math.max(10, Math.round(maxX - minX)));
  for (let i = 0; i < steps && draw.length < 500; i++) {
    const x = minX + (maxX - minX) * (i + 0.5) / steps;
    const hits = [];
    for (let k = 1; k < ring.length; k++) {
      const [xa, ya] = ring[k - 1], [xb, yb] = ring[k];
      if ((xa - x) * (xb - x) <= 0 && xa !== xb) {
        const t = (x - xa) / (xb - xa);
        hits.push(ya + (yb - ya) * t);
      }
    }
    hits.sort((a, b) => a - b);
    for (let h = 0; h + 1 < hits.length; h += 2) {
      const top = Math.round(Math.min(hits[h], hits[h + 1]));
      const bot = Math.round(Math.max(hits[h], hits[h + 1]));
      if (bot > top) push(draw, ['fill', Math.round(x), top, Math.round(x) + 1, bot]);
    }
  }
}

function linearFit(points) {
  const valid = points.filter(([, y]) => Number.isFinite(y));
  if (valid.length < 2) throw Error('Regression needs at least two points');
  const n = valid.length;
  const sx = valid.reduce((s, [x]) => s + x, 0);
  const sy = valid.reduce((s, [, y]) => s + y, 0);
  const sxx = valid.reduce((s, [x]) => s + x * x, 0);
  const sxy = valid.reduce((s, [x, y]) => s + x * y, 0);
  const den = n * sxx - sx * sx;
  if (!den) throw Error('Regression needs varying x');
  const slope = (n * sxy - sx * sy) / den;
  const intercept = (sy - slope * sx) / n;
  return {slope, intercept};
}

function readTableSeries(readTable, readTableGroups, spec) {
  const m = /^from\s+#([\w:.-]+?)\s*:\s*(.+?)\s*->\s*(.+)$/.exec(spec.trim());
  if (!m) throw Error('Expected from #table: x -> y');
  const [head, ...data] = readTable(m[1]);
  const groups = readTableGroups?.(m[1]);
  const qualified = groups?.map((group, i) => group + '.' + head[i]) || [];
  function column(key) {
    const names = head.includes(key) ? head : qualified;
    const index = names.indexOf(key);
    if (index < 0 || index !== names.lastIndexOf(key))
      throw Error('Expected one column named ' + key + ' in #' + m[1]);
    return index;
  }
  const x = column(m[2]);
  const keys = m[3].split(',').map(name => name.trim());
  if (!keys.length || keys.some(key => !key) || keys.length > 8) throw Error('Expected 1 to 8 value columns');
  const indices = keys.map(column);
  const series = keys.map((name, k) => ({
    name,
    points: data.map(row => {
      const xv = Number(row[x]);
      const yv = Number(row[indices[k]]);
      if (!Number.isFinite(xv) || !Number.isFinite(yv)) throw Error('Expected numeric table coordinates');
      return [xv, yv];
    })
  }));
  return series;
}

function sampleFunction(source, a, b, steps, breaks) {
  const fn = expression(source);
  const xs = [], ys = [];
  for (let i = 0; i <= steps; i++) {
    const x = i === steps ? b : a + (b - a) * (i / steps);
    xs.push(x);
    ys.push(breaks?.some(v => Math.abs(v - x) < (b - a) / steps / 2) ? NaN : fn(x));
  }
  return {name: source, xs, ys, fn, breaks: breaks || []};
}

function polarProject(r, theta, cx, cy, radius, rmax) {
  const rr = radius * (r / rmax);
  return [cx + rr * Math.cos(theta), cy - rr * Math.sin(theta)];
}

function fitCanvas(draw, width, height) {
  for (const item of draw) {
    item[1] = Math.max(0, Math.min(width, item[1]));
    item[2] = Math.max(0, Math.min(height, item[2]));
    if (item[0] === 'text') item[3] = Math.max(1, Math.min(width, item[3]));
    else {
      item[3] = Math.max(0, Math.min(width, item[3]));
      item[4] = Math.max(0, Math.min(height, item[4]));
    }
  }
  return draw.filter(item => item[0] !== 'arrow' || item[1] === item[3] && item[4] > item[2]);
}

function parseExtended({form, title, body, reference, locale, readTable, readTableGroups}, n) {
  const text = form === 'line' ? title : body;
  const labels = {}, ranges = {};
  const series = [];
  let kind = 'linear';
  let logX = false, logY = false;
  let mark = 'circle', lineStyle = 'solid', treatment = 'solid', cycle = false;
  let clip = true, axisMode = 'left', fit = false;
  let ticksX = null, ticksY = null, ticksY2 = null;
  let y2range = null, y2series = null;
  const annotations = [], errors = [];
  let graphic = null, matrix = null, quiver = null, patches = [];
  let domainBreaks = [];
  let expr = null, symbolic = null, symbolicY = null, colour = 'teal', colourMap = false, colourBar = false;
  let legendNames = [], scale = 1, namedStyle = '';
  const cycleInks = ['line', 'grid', 'fill', 'box'];
  const lines = text.trim().split(/\n+/);
  for (let i = 0; i < lines.length; i++) {
    const line = lines[i].trim();
    if (!line) continue;
    let m;
    if ((m = /^(xlabel|ylabel|zlabel|y2label)\s*:\s*(.+)$/.exec(line))) {
      if (labels[m[1]]) throw Error('Duplicate axis label');
      if (m[2].length > 48) throw Error('Axis label too long');
      labels[m[1]] = m[2];
      continue;
    }
    if ((m = /^([xy])\s*:\s*(.+)$/.exec(line))) {
      if (ranges[m[1]]) throw Error('Duplicate axis range');
      ranges[m[1]] = bounds(m[2]);
      continue;
    }
    if ((m = /^y2\s*:\s*(.+)$/.exec(line))) {
      y2range = bounds(m[1]);
      continue;
    }
    if ((m = /^log\s+(x|y|xy|log-x|log-y|log-log)$/.exec(line)) || (m = /^scale\s*:\s*(log-x|log-y|log-log|linear)$/.exec(line))) {
      const mode = m[1];
      logX = mode === 'x' || mode === 'xy' || mode === 'log-x' || mode === 'log-log';
      logY = mode === 'y' || mode === 'xy' || mode === 'log-y' || mode === 'log-log';
      if (mode === 'linear') logX = logY = false;
      continue;
    }
    if ((m = /^ticks\s+x\s*:\s*(.+)$/.exec(line))) {
      ticksX = m[1].split(',').map(s => s.trim());
      continue;
    }
    if ((m = /^ticks\s+y\s*:\s*(.+)$/.exec(line))) {
      ticksY = m[1].split(',').map(s => s.trim());
      continue;
    }
    if ((m = /^ticks\s+y2\s*:\s*(.+)$/.exec(line))) {
      ticksY2 = m[1].split(',').map(s => s.trim());
      continue;
    }
    if ((m = /^(smooth|const|constant|jump|comb|polar|smith|mesh|area|closed|hist|histogram|boxplot|stacked|tieline|patch|matrix|quiver|linear)$/.exec(line))) {
      kind = m[1] === 'constant' ? 'const' : m[1] === 'histogram' ? 'hist' : m[1];
      continue;
    }
    if ((m = /^legend\s*:\s*(.+)$/.exec(line))) {
      legendNames = m[1].split(',').map(s => s.trim()).filter(Boolean);
      continue;
    }
    if ((m = /^expression\s*:\s*(.+)$/.exec(line))) {
      expr = m[1].trim();
      continue;
    }
    if ((m = /^symbolic\s+y\s*:\s*(.+)$/i.exec(line))) {
      symbolicY = m[1].split(',').map(s => s.trim()).filter(Boolean);
      continue;
    }
    if ((m = /^symbolic\s+x\s*:\s*(.+)$/i.exec(line))) {
      symbolic = m[1].split(',').map(s => s.trim()).filter(Boolean);
      continue;
    }
    if ((m = /^symbolic\s*:\s*(.+)$/i.exec(line))) {
      symbolic = m[1].split(',').map(s => s.trim()).filter(Boolean);
      continue;
    }
    if (/^(?:colormap|colourmap)(?:\s*:\s*\w+)?$/.test(line)) {
      colourMap = true;
      continue;
    }
    if (/^(?:colorbar|colourbar)(?:\s*:\s*(?:on|yes))?$/.test(line)) {
      colourBar = true;
      continue;
    }
    if ((m = /^scale\s*:\s*([0-9.]+)$/.exec(line))) {
      scale = Number(m[1]);
      if (!(scale > 0) || scale > 4) throw Error('Expected scale between 0 and 4');
      continue;
    }
    if ((m = /^type\s*:\s*(\w+)$/.exec(line))) {
      kind = m[1];
      continue;
    }
    if ((m = /^(?:mark|markers)\s*:\s*(\w+)$/.exec(line))) {
      mark = m[1];
      if (!['circle', 'square', 'box', 'diamond', 'none', 'dot'].includes(mark))
        throw Error('Expected mark circle, square, diamond or none');
      continue;
    }
    if (/^(?:style|linestyle)\s*:/.test(line)) {
      const style = /^(?:style|linestyle)\s*:\s*(\w+)$/.exec(line);
      if (!style) throw Error('Expected a named plot style or line style');
      const key = style[1];
      if (namedStyles[key]) {
        namedStyle = key;
        const spec = namedStyles[key];
        if (spec.mark) mark = spec.mark;
        if (spec.lineStyle) lineStyle = spec.lineStyle;
        if (spec.axis) axisMode = spec.axis;
        if (spec.cycle) cycle = true;
      } else if (['solid', 'dashed', 'dotted'].includes(key)) lineStyle = key;
      else throw Error('Expected style solid, dashed, dotted, scientific, marks, dense or report');
      continue;
    }
    if ((m = /^(?:treatment|colour|color)\s*:\s*(\w+)$/.exec(line))) {
      const key = m[1];
      if (['solid', 'outline', 'hatch', 'dot'].includes(key)) treatment = key;
      else if (colourInk[key]) colour = key;
      else throw Error('Expected a plot colour or treatment');
      continue;
    }
    if (/^cycle\s*(?::\s*on)?$/.test(line)) {
      cycle = true;
      continue;
    }
    if ((m = /^clip\s*:\s*(on|off)$/.exec(line))) {
      clip = m[1] === 'on';
      continue;
    }
    if ((m = /^axis\s*:\s*(box|left|open)$/.exec(line))) {
      axisMode = m[1];
      continue;
    }
    if (/^fit(?:\s*:\s*linear)?$/.test(line) || line === 'regression') {
      fit = true;
      continue;
    }
    if ((m = /^break\s*:\s*(.+)$/.exec(line))) {
      domainBreaks.push(bounds(m[1]));
      continue;
    }
    if ((m = /^annotate\s+([^,]+)\s*,\s*([^:]+)\s*:\s*(.{1,80})$/.exec(line))) {
      annotations.push([expression(m[1].trim())(NaN), expression(m[2].trim())(NaN), m[3]]);
      continue;
    }
    if ((m = /^error\s+(.+)$/.exec(line))) {
      errors.push(m[1]);
      continue;
    }
    if ((m = /^(?:graphic|image)\s*:\s*(\S+)$/.exec(line))) {
      graphic = m[1];
      continue;
    }
    if ((m = /^coordinates\s*:?\s*(.*)$/.exec(line))) {
      let list = m[1];
      while (i + 1 < lines.length && /^\s*[\d(nan+-]/.test(lines[i + 1]) && !optionLine.test(lines[i + 1].trim()) && !/^[xy]\s*:/.test(lines[i + 1].trim()))
        list += ' ' + lines[++i].trim();
      series.push({name: legendNames[series.length] || 'data', points: symbolize(parseCoordList(list), symbolic)});
      continue;
    }
    if (/^from\s+#/.test(line)) {
      series.push(...readTableSeries(readTable, readTableGroups, line));
      continue;
    }
    if (/^data\s*:?\s*$/.test(line) || /^file\s*:/.test(line)) {
      const rows = [];
      if (/^file\s*:/.test(line)) {
        const spec = line.slice(5).trim();
        if (spec.startsWith('#')) series.push(...readTableSeries(readTable, readTableGroups, 'from ' + spec));
        else {
          const parsed = parsePlotRows(readManuscriptFile(spec.split(/\s+/)[0]));
          series.push({name: parsed.header?.[1] || spec, points: symbolize(parsed.points, symbolic)});
        }
      } else {
        while (i + 1 < lines.length && lines[i + 1].trim() && !optionLine.test(lines[i + 1].trim()) && !/^[xy]\s*:/.test(lines[i + 1].trim()))
          rows.push(lines[++i].trim());
        series.push({name: 'data', points: symbolize(parsePlotRows(rows.join('\n')).points, symbolic)});
      }
      continue;
    }
    if ((m = /^matrix\s*:\s*(.+)$/.exec(line))) {
      matrix = m[1].split(/\s*;\s*/).map(row => row.split(/[,\s]+/).map(numeric));
      kind = 'matrix';
      continue;
    }
    if ((m = /^quiver\s*:\s*(.+)$/.exec(line))) {
      quiver = [];
      const parts = m[1].split(/\s*;\s*/);
      for (const part of parts) {
        const nums = part.split(/[,\s]+/).map(numeric);
        if (nums.length !== 4) throw Error('Expected quiver x y u v');
        quiver.push(nums);
      }
      kind = 'quiver';
      continue;
    }
    if ((m = /^patch\s*:\s*(.+)$/.exec(line))) {
      patches.push(parseCoordList(m[1]));
      kind = 'patch';
      continue;
    }
    if ((m = /^exclude\s*:\s*(.*)$/.exec(line))) {
      const curve = series.at(-1);
      if (!curve || !curve.fn) throw Error('Use exclude after a function');
      curve.breaks = m[1].split(',').map(t => expression(t.trim())(NaN));
      continue;
    }
    if ((m = /^y2\s*=\s*(.+)$/.exec(line)) || (m = /^right\s*:\s*(.+)$/.exec(line))) {
      y2series = m[1];
      continue;
    }
    if ((m = /^y2\s+from\s+#(.+)$/.exec(line))) {
      const extra = readTableSeries(readTable, readTableGroups, 'from #' + m[1]);
      extra.forEach(item => series.push({...item, axis: 2}));
      continue;
    }
    if (kind === 'quiver' && /^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?\s+[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?\s+[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?\s+[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/.test(line)) {
      const nums = line.split(/\s+/).map(numeric);
      if (nums.length === 4) {
        quiver.push(nums);
        continue;
      }
    }
    const source = line.replace(/^(?:y|f\(x\))\s*=\s*/, '');
    series.push({name: source, source, fn: expression(source), breaks: null});
  }
  if (symbolicY) {
    for (const item of series) {
      if (item.points) item.points = symbolizeY(item.points, symbolicY);
    }
    if (!ranges.y) ranges.y = [0, Math.max(0, symbolicY.length - 1)];
  }
  if (graphic && !series.length && !matrix && !quiver && !patches.length) {
    const width = 400, height = 196;
    const left = 52, top = 44, right = 360, bottom = 142;
    const inset = [left, top, right, bottom];
    const frame = [];
    if (labels.xlabel) push(frame, ['text', 200, 182, 160, labels.xlabel]);
    if (labels.ylabel) push(frame, ['text', 18, 28, 80, labels.ylabel]);
    if (legendNames[0]) push(frame, ['text', 312, 12, 80, legendNames[0]]);
    return [n.heading(heading(locale, reference, form !== 'line' ? title : '')),
            n.drawing(width, height, fitCanvas(frame, width, height), {
              graphic,
              crop: [210, 0, 420, 248],
              plotInset: inset
            })];
  }
  const [a0, b0] = ranges.x || (series.some(s => s.points) ?
    [Math.min(...series.flatMap(s => s.points.map(p => p[0]))),
     Math.max(...series.flatMap(s => s.points.map(p => p[0])))] : [-5, 5]);
  let a = a0, b = b0;
  if (!(a < b)) {
    a -= 1;
    b += 1;
  }
  const steps = 64;
  const curves = [];
  for (const item of series) {
    if (item.fn) {
      const sampled = sampleFunction(item.source, a, b, steps, item.breaks);
      curves.push({name: item.name, points: sampled.xs.map((x, i) => [x, sampled.ys[i]]), fn: sampled.fn});
    } else curves.push({...item, points: applyExpression(item.points, expr)});
  }
  if (y2series) {
    const sampled = sampleFunction(y2series, a, b, steps, null);
    curves.push({name: y2series, points: sampled.xs.map((x, i) => [x, sampled.ys[i]]), axis: 2, fn: sampled.fn});
  }
  if (!curves.length && !matrix && !quiver && !patches.length)
    throw Error('Expected a function, coordinates or file data');
  if (curves.length > 8) throw Error('Expected at most 8 series');
  if (!clip) {
    const ys = curves.flatMap(c => c.points.map(p => p[1])).filter(Number.isFinite);
    const xs = curves.flatMap(c => c.points.map(p => p[0])).filter(Number.isFinite);
    if (xs.length && !ranges.x) ranges.x = [Math.min(...xs), Math.max(...xs)];
    if (ys.length && !ranges.y) ranges.y = [Math.min(...ys), Math.max(...ys)];
  }

  const dual = Boolean(y2series || curves.some(c => c.axis === 2) || labels.y2label);
  const colourScale = colourBar || colourMap || kind === 'mesh' || kind === 'matrix';
  const left = 52, right = dual || colourScale ? 348 : 380, top = 44, bottom = 182;
  const width = dual || colourScale ? 430 : Math.round(400 * Math.max(0.7, Math.min(1.2, scale)));
  const height = labels.xlabel || fit || dual ? 220 : 208;
  const draw = [];
  const fmt = v => String(Number(Number(v).toPrecision(4)));

  if (kind === 'polar') {
    const cx = 200, cy = 112, radius = 78;
    push(draw, ['box', cx - radius, cy - radius, cx + radius, cy + radius]);
    for (let k = 1; k <= 3; k++) {
      const r = Math.round(radius * k / 3);
      for (let t = 0; t < 24; t++) {
        const a0 = t * Math.PI / 12, a1 = (t + 1) * Math.PI / 12;
        push(draw, ['grid', Math.round(cx + r * Math.cos(a0)), Math.round(cy - r * Math.sin(a0)),
                    Math.round(cx + r * Math.cos(a1)), Math.round(cy - r * Math.sin(a1))]);
      }
    }
    for (let t = 0; t < 8; t++) {
      const ang = t * Math.PI / 4;
      push(draw, ['grid', cx, cy, Math.round(cx + radius * Math.cos(ang)), Math.round(cy - radius * Math.sin(ang))]);
      let tx = Math.round(cx + (radius + 18) * Math.cos(ang));
      let ty = Math.round(cy - (radius + 18) * Math.sin(ang));
      if (t === 6) {
        tx = cx - 34;
        ty = cy + radius + 16;
      }
      push(draw, ['text', tx, ty, 28, String(t * 45)]);
    }
    for (let k = 1; k <= 3; k++)
      push(draw, ['text', cx + Math.round(radius * k / 3), cy + 10, 24, String(k)]);
    const all = curves.flatMap(c => c.points.filter(([, y]) => Number.isFinite(y)));
    const rmax = Math.max(1e-9, ...all.map(([, y]) => Math.abs(y)));
    for (const [j, curve] of curves.entries()) {
      const style = cycle ? ['solid', 'dashed', 'dotted'][j % 3] : lineStyle;
      let prev = null;
      for (const [x, y] of curve.points) {
        if (!Number.isFinite(y)) {
          prev = null;
          continue;
        }
        const pt = polarProject(Math.abs(y), x, cx, cy, radius, rmax);
        if (prev) dashLine(draw, prev[0], prev[1], pt[0], pt[1], style);
        marker(draw, pt[0], pt[1], mark === 'none' ? 'none' : 'square', 2);
        prev = pt;
      }
    }
    if (labels.ylabel) push(draw, ['text', 14, cy, 52, labels.ylabel]);
    if (labels.xlabel) push(draw, ['text', 200, 222, 80, labels.xlabel]);
    const polarLegends = legendNames.length ? legendNames : [];
    polarLegends.forEach((name, j) => {
      dashLine(draw, 56 + j * 88, 8, 72 + j * 88, 8, lineStyle);
      push(draw, ['text', 108 + j * 88, 12, 72, name]);
    });
    const polarHeight = labels.xlabel || polarLegends.length ? Math.max(height, 228) : height;
    return [n.heading(heading(locale, reference, form !== 'line' ? title : '')),
            n.drawing(width, polarHeight, fitCanvas(draw, width, polarHeight))];
  }

  if (kind === 'smith') {
    drawSmith(draw, curves, {mark, lineStyle, cycle});
    if (labels.xlabel) push(draw, ['text', 200, 208, 160, labels.xlabel]);
    if (labels.ylabel) push(draw, ['text', 18, 28, 70, labels.ylabel]);
    legendNames.forEach((name, j) => {
      dashLine(draw, 56 + j * 88, 8, 72 + j * 88, 8, lineStyle);
      push(draw, ['text', 108 + j * 88, 12, 72, name]);
    });
    const smithHeight = legendNames.length ? Math.max(height, 220) : height;
    return [n.heading(heading(locale, reference, form !== 'line' ? title : '')),
            n.drawing(width, smithHeight, fitCanvas(draw, width, smithHeight))];
  }

  if (kind === 'matrix' && matrix) {
    const rows = matrix.length, cols = matrix[0].length;
    if (!rows || matrix.some(row => row.length !== cols)) throw Error('Expected a rectangular matrix');
    const values = matrix.flat();
    const lo = Math.min(...values), hi = Math.max(...values) || 1;
    const cellW = Math.floor(280 / cols), cellH = Math.floor(140 / rows);
    for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) {
      const dens = (matrix[r][c] - lo) / ((hi - lo) || 1);
      shadeCell(draw, 60 + c * cellW, 36 + r * cellH, 60 + (c + 1) * cellW - 1, 36 + (r + 1) * cellH - 1, dens);
      if (cellW > 18 && cellH > 12)
        push(draw, ['text', 60 + c * cellW + cellW / 2, 36 + r * cellH + cellH / 2, cellW - 2, fmt(matrix[r][c])]);
    }
    for (let i = 0; i <= 4; i++) {
      const dens = i / 4;
      shadeCell(draw, 378, 40 + i * 24, 396, 60 + i * 24, dens);
      push(draw, ['text', 368, 50 + i * 24, 24, fmt(lo + (hi - lo) * dens)]);
    }
    push(draw, ['text', 378, 170, 56, 'colormap']);
    for (let c = 0; c < cols; c++) {
      const cx = 60 + c * cellW + cellW / 2;
      push(draw, ['text', Math.round(cx), 36 + rows * cellH + 14, Math.max(20, cellW - 4), String(c + 1)]);
    }
    for (let r = 0; r < rows; r++) {
      const cy = 36 + r * cellH + cellH / 2;
      push(draw, ['text', 42, Math.round(cy), 24, String(r + 1)]);
    }
    if (labels.xlabel) push(draw, ['text', 200, 36 + rows * cellH + 32, 120, labels.xlabel]);
    if (labels.ylabel) push(draw, ['text', 18, 36 + (rows * cellH) / 2, 48, labels.ylabel]);
    const matrixLegends = legendNames.length ? legendNames : (labels.legend ? [] : []);
    const names = matrixLegends.length ? matrixLegends : [];
    if (legendNames.length) {
      legendNames.forEach((name, j) => {
        shadeCell(draw, 50 + j * 90, 6, 66 + j * 90, 22, 0.55);
        push(draw, ['text', 108 + j * 90, 14, 72, name]);
      });
    }
    const matrixHeight = labels.xlabel ? Math.max(200, 36 + rows * cellH + 48) : 188;
    return [n.heading(heading(locale, reference, form !== 'line' ? title : '')),
            n.drawing(420, matrixHeight, fitCanvas(draw, 420, matrixHeight))];
  }

  const xsAll = curves.flatMap(c => c.points.map(p => p[0])).filter(Number.isFinite);
  const ysMain = curves.filter(c => c.axis !== 2).flatMap(c => c.points.map(p => p[1])).filter(Number.isFinite);
  if (quiver) for (const [x, y, u, v] of quiver) {
    xsAll.push(x, x + u);
    ysMain.push(y, y + v);
  }
  for (const patch of patches) for (const [x, y] of patch) {
    xsAll.push(x);
    ysMain.push(y);
  }
  const ysRight = curves.filter(c => c.axis === 2).flatMap(c => c.points.map(p => p[1])).filter(Number.isFinite);
  if (logX && xsAll.some(v => !(v > 0))) throw Error('Logarithmic x coordinates must be positive');
  if (logY && ysMain.some(v => !(v > 0))) throw Error('Logarithmic y coordinates must be positive');
  if (kind === 'stacked') {
    const count = Math.max(0, ...curves.map(c => c.points.length));
    for (let i = 0; i < count; i++) {
      const sum = curves.reduce((s, c) => s + (c.points[i]?.[1] || 0), 0);
      if (Number.isFinite(sum)) ysMain.push(sum);
    }
  }
  if (!xsAll.length || !ysMain.length) throw Error('Expected plottable coordinates');
  let xMin = ranges.x ? ranges.x[0] : Math.min(...xsAll);
  let xMax = ranges.x ? ranges.x[1] : Math.max(...xsAll);
  let yMin = ranges.y ? ranges.y[0] : Math.min(...ysMain);
  let yMax = ranges.y ? ranges.y[1] : Math.max(...ysMain);
  if (xMin === xMax) {
    xMin -= 1;
    xMax += 1;
  }
  if (yMin === yMax) {
    yMin -= 1;
    yMax += 1;
  }
  if (ticksX && !ranges.x) {
    for (const raw of ticksX) {
      const v = Number(raw);
      if (Number.isFinite(v)) {
        xMin = Math.min(xMin, v);
        xMax = Math.max(xMax, v);
      }
    }
  }
  if (ticksY && !ranges.y) {
    for (const raw of ticksY) {
      const v = Number(raw);
      if (Number.isFinite(v)) {
        yMin = Math.min(yMin, v);
        yMax = Math.max(yMax, v);
      }
    }
  }
  if (kind === 'hist') {
    const values = (curves[0].points || []).map(p => Number.isFinite(p[1]) ? p[1] : p[0]).filter(Number.isFinite);
    const bins = Math.min(8, Math.max(3, Math.round(Math.sqrt(values.length))));
    const lo = Math.min(...values), hi = Math.max(...values);
    const counts = Array.from({length: bins}, () => 0);
    for (const v of values) counts[Math.min(bins - 1, Math.floor((v - lo) / ((hi - lo) || 1) * bins))]++;
    curves[0].hist = {values, bins, lo, hi, counts, maxC: Math.max(...counts, 1)};
    xMin = lo; xMax = hi === lo ? lo + 1 : hi;
    yMin = 0; yMax = Math.max(1, curves[0].hist.maxC);
    ranges.x = [xMin, xMax];
    ranges.y = [yMin, yMax];
  }
  const xScale = niceTicks(logX ? Math.log10(Math.max(xMin, 1e-12)) : xMin, logX ? Math.log10(xMax) : xMax);
  const yScale = niceTicks(logY ? Math.log10(Math.max(yMin, 1e-12)) : yMin, logY ? Math.log10(yMax) : yMax);
  const broken = domainBreaks.reduce((sum, [lo, hi]) => sum + Math.max(0, hi - lo), 0);
  const X = v => {
    if (domainBreaks.some(([lo, hi]) => v > lo && v < hi)) return NaN;
    let shifted = v;
    for (const [lo, hi] of domainBreaks) if (v >= hi) shifted -= hi - lo;
    const t = logX ? Math.log10(shifted) : shifted;
    const rawLo = logX ? Math.log10(Math.max(xMin, 1e-12)) : (ranges.x ? xMin : xScale.low);
    const rawHi = logX ? Math.log10(xMax) : (ranges.x ? xMax : xScale.high);
    const lo = rawLo, hi = rawHi - (logX ? 0 : broken);
    return left + (right - left) * (t - lo) / ((hi - lo) || 1);
  };
  const Y = (v, axis = 1) => {
    if (axis === 2 && ysRight.length) {
      const lo = y2range ? y2range[0] : Math.min(...ysRight);
      const hi = y2range ? y2range[1] : Math.max(...ysRight);
      return bottom - (bottom - top) * (v - lo) / ((hi - lo) || 1);
    }
    const t = logY ? Math.log10(v) : v;
    const lo = logY ? Math.log10(Math.max(yMin, 1e-12)) : (ranges.y ? yMin : yScale.low);
    const hi = logY ? Math.log10(yMax) : (ranges.y ? yMax : yScale.high);
    return bottom - (bottom - top) * (t - lo) / ((hi - lo) || 1);
  };

  const xTickVals = kind === 'hist' ? [] : (ticksX || (logX ? logTicks(xMin, xMax) : xScale.ticks));
  const yTickVals = symbolicY ? null : (ticksY || (kind === 'hist' ? niceTicks(0, Math.max(1, yMax)).ticks : (logY ? logTicks(yMin, yMax) : yScale.ticks)));
  const catsEarly = symbolicY ? null : curves[0]?.points?.map(p => p[2]).filter(name => typeof name === 'string' && name);
  for (const raw of xTickVals.slice(0, 8)) {
    const value = Number(raw);
    const label = Number.isFinite(value) ? fmt(value) : raw;
    const x = Number.isFinite(value) ? X(value) : left;
    if (Number.isFinite(x) && x >= left - 1 && x <= right + 1) {
      push(draw, ['grid', Math.round(x), top, Math.round(x), bottom]);
      if (!catsEarly?.length) push(draw, ['text', Math.round(x), 196, 42, label]);
    }
  }
  if (symbolicY) {
    for (let i = 0; i < symbolicY.length; i++) {
      const y = Y(i);
      if (y >= top - 1 && y <= bottom + 1) {
        push(draw, ['grid', left, Math.round(y), right, Math.round(y)]);
        push(draw, ['text', 24, Math.round(y), 48, symbolicY[i]]);
      }
    }
  } else for (const raw of yTickVals.slice(0, 8)) {
    const value = Number(raw);
    const label = Number.isFinite(value) ? fmt(value) : raw;
    const y = Number.isFinite(value) ? Y(value) : bottom;
    if (y >= top - 1 && y <= bottom + 1) {
      push(draw, ['grid', left, Math.round(y), right, Math.round(y)]);
      push(draw, ['text', 24, Math.round(y), 42, label]);
    }
  }
  if (axisMode !== 'open') {
    push(draw, ['line', left, top, left, bottom]);
    push(draw, ['line', left, bottom, right, bottom]);
  }
  if (axisMode === 'box') {
    push(draw, ['line', right, top, right, bottom]);
    push(draw, ['line', left, top, right, top]);
  }
  if (ysRight.length) {
    push(draw, ['line', right, top, right, bottom]);
    const y2lo = y2range ? y2range[0] : Math.min(...ysRight);
    const y2hi = y2range ? y2range[1] : Math.max(...ysRight);
    const y2Ticks = ticksY2 || niceTicks(y2lo, y2hi).ticks;
    for (const raw of y2Ticks.slice(0, 6)) {
      const value = Number(raw);
      if (!Number.isFinite(value)) continue;
      const y = Y(value, 2);
      if (y >= top - 1 && y <= bottom + 1) {
        push(draw, ['line', right, Math.round(y), right + 4, Math.round(y)]);
        push(draw, ['text', right + 28, Math.round(y), 40, fmt(value)]);
      }
    }
    if (labels.y2label) push(draw, ['text', right + 36, 28, 70, labels.y2label]);
  }
  for (const [lo] of domainBreaks) {
    const xa = Math.round(X(lo));
    if (!Number.isFinite(xa)) continue;
    push(draw, ['line', xa - 4, bottom - 6, xa + 1, bottom + 6]);
    push(draw, ['line', xa + 2, bottom - 6, xa + 7, bottom + 6]);
    push(draw, ['line', xa - 4, top - 6, xa + 1, top + 6]);
    push(draw, ['line', xa + 2, top - 6, xa + 7, top + 6]);
  }
  if (labels.xlabel) push(draw, ['text', Math.round((left + right) / 2), 210, 160, labels.xlabel]);
  if (labels.ylabel) push(draw, ['text', 18, 28, 70, labels.ylabel]);
  if (labels.zlabel) push(draw, ['text', 300, 20, 90, labels.zlabel]);

  if (kind === 'quiver' && quiver) {
    for (const [x, y, u, v] of quiver) {
      const x0 = X(x), y0 = Y(y), x1 = X(x + u), y1 = Y(y + v);
      marker(draw, x0, y0, 'circle', 2);
      dashLine(draw, x0, y0, x1, y1, 'solid');
      const ang = Math.atan2(y0 - y1, x1 - x0);
      push(draw, ['line', Math.round(x1), Math.round(y1),
                  Math.round(x1 - 6 * Math.cos(ang - 0.4)), Math.round(y1 + 6 * Math.sin(ang - 0.4))]);
      push(draw, ['line', Math.round(x1), Math.round(y1),
                  Math.round(x1 - 6 * Math.cos(ang + 0.4)), Math.round(y1 + 6 * Math.sin(ang + 0.4))]);
    }
  }

  if (kind === 'hist') {
    const hist = curves[0].hist;
    hist.counts.forEach((c, i) => {
      const x0 = left + (right - left) * i / hist.bins, x1 = left + (right - left) * (i + 1) / hist.bins;
      const y = Y(c);
      push(draw, ['fill', Math.round(x0) + 1, Math.round(y), Math.round(x1) - 1, bottom]);
      const aBin = hist.lo + (hist.hi - hist.lo) * i / hist.bins, bBin = hist.lo + (hist.hi - hist.lo) * (i + 1) / hist.bins;
      push(draw, ['text', Math.round((x0 + x1) / 2), bottom + 14, Math.max(36, Math.round(x1 - x0) - 2), fmt(aBin) + '-' + fmt(bBin)]);
    });
  } else if (kind === 'boxplot') {
    curves.forEach((curve, j) => {
      const vals = curve.points.map(p => p[1]).filter(Number.isFinite).sort((a, b) => a - b);
      if (vals.length < 2) throw Error('Box plots need at least two values');
      const q = p => vals[Math.min(vals.length - 1, Math.floor(p * (vals.length - 1)))];
      const x = left + (right - left) * (j + 0.5) / curves.length;
      const y0 = Y(vals[0]), y1 = Y(q(0.25)), y2 = Y(q(0.5)), y3 = Y(q(0.75)), y4 = Y(vals.at(-1));
      push(draw, ['line', Math.round(x), Math.round(y0), Math.round(x), Math.round(y4)]);
      push(draw, ['box', Math.round(x) - 10, Math.round(Math.min(y1, y3)), Math.round(x) + 10, Math.round(Math.max(y1, y3))]);
      push(draw, ['line', Math.round(x) - 10, Math.round(y2), Math.round(x) + 10, Math.round(y2)]);
      marker(draw, x, Y(q(0.5)), 'diamond', 3);
      push(draw, ['text', Math.round(x), 196, 50, legendNames[j] || curve.name]);
    });
  } else if (kind === 'patch') {
    for (const patch of patches) {
      const pts = patch.map(([x, y]) => [X(x), Y(y)]);
      polyFillClosed(draw, pts);
      for (let i = 1; i < pts.length; i++) dashLine(draw, pts[i - 1][0], pts[i - 1][1], pts[i][0], pts[i][1], lineStyle);
      dashLine(draw, pts.at(-1)[0], pts.at(-1)[1], pts[0][0], pts[0][1], lineStyle);
      for (const p of pts) marker(draw, p[0], p[1], 'square', 3);
    }
  } else if (kind === 'quiver') {
    // Vector field geometry is drawn above the coordinate frame.
  } else {
    const styles = ['solid', 'dashed', 'dotted'];
    const marks = ['circle', 'square', 'diamond'];
    const strokeRgb = (!cycle && colourStroke[colour]) ? colourStroke[colour] : null;
    let stacked = curves.map(c => c.points.map(p => p[1]));
    if (kind === 'stacked') {
      stacked = curves.map((c, j) => c.points.map((p, i) =>
        curves.slice(0, j + 1).reduce((s, item) => s + (item.points[i]?.[1] || 0), 0)));
    }
    for (const [j, curve] of curves.entries()) {
      const axis2 = curve.axis === 2;
      const style = axis2 ? 'dashed'
        : (namedStyle === 'report' ? (j === 0 ? 'solid' : 'dashed') : (cycle ? styles[j % 3] : lineStyle));
      const mk = axis2 ? 'diamond'
        : (namedStyle === 'report' ? 'diamond'
          : (kind === 'tieline' && curves.length > 1 ? (j === 0 ? 'circle' : 'square')
            : (cycle ? marks[j % marks.length] : mark)));
      const ink = axis2 ? 'box' : (cycle ? cycleInks[j % cycleInks.length] : (colourInk[colour] || 'line'));
      const rgb = (axis2 || cycle) ? null : strokeRgb;
      const pts = curve.points.map((p, i) => [p[0], kind === 'stacked' ? stacked[j][i] : p[1]]);
      if (kind === 'smooth' && pts.length >= 3) {
        const dense = catmullRom(pts.filter(p => p.every(Number.isFinite)), 5);
        pts.length = 0;
        pts.push(...dense);
      }
      const mapped = [];
      for (const [x, y] of pts) {
        if (!Number.isFinite(x) || !Number.isFinite(y) || (logX && !(x > 0)) || (logY && !(y > 0)) ||
            domainBreaks.some(([lo, hi]) => x > lo && x < hi)) {
          mapped.push(null);
          continue;
        }
        let px = X(x), py = Y(y, curve.axis);
        if (!clip && Number.isFinite(px) && Number.isFinite(py)) {
          px = Math.max(left, Math.min(right, px));
          py = Math.max(top, Math.min(bottom, py));
        }
        if (!Number.isFinite(px) || clip && (px < left || px > right || py < top || py > bottom)) {
          mapped.push(null);
          continue;
        }
        mapped.push([px, py, x, y]);
      }
      if (kind === 'area') {
        const vis = mapped.filter(Boolean);
        if (vis.length) {
          const band = vis.map(p => [p[0], p[1]]);
          polyFill(draw, band, bottom, left, right);
          if (treatment === 'hatch') hatchFillBand(draw, band, bottom, left, right);
        }
      } else if (kind === 'stacked') {
        const bandTop = [], bandBot = [];
        for (let i = 0; i < mapped.length; i++) {
          const p = mapped[i];
          if (!p) continue;
          bandTop.push([p[0], p[1]]);
          bandBot.push([p[0], j === 0 ? bottom : Y(stacked[j - 1][i], curve.axis)]);
        }
        if (bandTop.length >= 2) polyFillBetween(draw, bandTop, bandBot);
        if (j === 1 && bandTop.length >= 2) {
          for (let x = bandTop[0][0]; x <= bandTop.at(-1)[0] && draw.length < 500; x += 8)
            push(draw, ['line', Math.round(x), Math.round(interpY(bandBot, x)), Math.round(x + 5),
                        Math.round(interpY(bandTop, x))]);
        }
      }
      if (kind === 'closed') {
        const vis = mapped.filter(Boolean);
        if (vis.length) {
          const ring = vis.map(p => [p[0], p[1]]);
          polyFillClosed(draw, ring, left, right);
          hatchClosedRegion(draw, ring, left, right, top, bottom);
        }
      }
      if (kind === 'comb') {
        for (const p of mapped) if (p) {
          dashLine(draw, p[0], bottom, p[0], p[1], style, ink, rgb);
          marker(draw, p[0], p[1], mk === 'none' ? 'circle' : mk);
        }
      } else if (kind === 'mesh') {
        const vis = mapped.filter(Boolean);
        vis.forEach((p, i) => {
          const shade = Math.max(0, Math.min(1, (p[3] - yMin) / ((yMax - yMin) || 1)));
          const x0 = i ? (vis[i - 1][0] + p[0]) / 2 : left;
          const x1 = i + 1 < vis.length ? (p[0] + vis[i + 1][0]) / 2 : right;
          shadeCell(draw, x0, top + 36, x1, bottom - 8, shade);
        });
      } else if (kind === 'tieline') {
        for (let i = 1; i < mapped.length; i++) {
          const p = mapped[i - 1], q = mapped[i];
          if (p && q) dashLine(draw, p[0], p[1], q[0], q[1], style, ink, rgb);
        }
        mapped.forEach(p => { if (p) marker(draw, p[0], p[1], mk, 3); });
        if (j === 0 && curves[1]) {
          const other = curves[1].points;
          curve.points.forEach((p, i) => {
            if (!other[i] || !Number.isFinite(p[1]) || !Number.isFinite(other[i][1])) return;
            const x = X(p[0]);
            if (!Number.isFinite(x)) return;
            const yA = Math.round(Y(p[1])), yB = Math.round(Y(other[i][1]));
            dashLine(draw, Math.round(x), yA, Math.round(x), yB, 'dotted', 'line');
          });
        }
      } else {
        for (let i = 1; i < mapped.length; i++) {
          const p = mapped[i - 1], q = mapped[i];
          if (!p || !q) continue;
          if (kind === 'const' || kind === 'constant') {
            dashLine(draw, p[0], p[1], q[0], p[1], style, ink, rgb);
            dashLine(draw, q[0], p[1], q[0], q[1], style, ink, rgb);
          } else if (kind === 'jump') {
            dashLine(draw, p[0], p[1], p[0], q[1], style, ink, rgb);
            dashLine(draw, p[0], q[1], q[0], q[1], style, ink, rgb);
          } else if (!domainBreaks.some(([lo, hi]) => Math.min(p[2], q[2]) < hi && Math.max(p[2], q[2]) > lo))
            dashLine(draw, p[0], p[1], q[0], q[1], style, ink, rgb);
        }
        if (mk !== 'none' && (kind === 'linear' || kind === 'smooth' || kind === 'const' || kind === 'constant' ||
            kind === 'jump')) {
          const stride = Math.max(1, Math.ceil(mapped.length / 12));
          mapped.forEach((p, idx) => {
            if (p && idx % stride === 0) marker(draw, p[0], p[1], treatment === 'dot' ? 'circle' : mk, 3);
          });
        }
        if (treatment === 'hatch') {
          const vis = mapped.filter(Boolean);
          if (vis.length) polyFill(draw, vis.map(p => [p[0], p[1]]), bottom);
        }
      }
    }
  }

  const legends = legendNames.length ? legendNames : curves.map(curve => curve.name)
    .filter(name => name && name.toLowerCase() !== String(labels.ylabel || '').toLowerCase() && name !== 'data');
  const legendStroke = (!cycle && colourStroke[colour]) ? colourStroke[colour] : null;
  legends.forEach((name, j) => {
    const axis2 = curves[j]?.axis === 2;
    const ink = axis2 ? 'box' : (cycle ? cycleInks[j % cycleInks.length] : (colourInk[colour] || 'line'));
    const style = axis2 ? 'dashed'
      : (namedStyle === 'report' ? (j === 0 ? 'solid' : 'dashed') : (cycle ? ['solid', 'dashed', 'dotted'][j % 3] : lineStyle));
    const mk = axis2 ? 'diamond'
      : (namedStyle === 'report' ? 'diamond'
        : (kind === 'tieline' && curves.length > 1 ? (j === 0 ? 'circle' : 'square')
          : (cycle ? ['circle', 'square', 'diamond'][j % 3] : mark)));
    dashLine(draw, 58 + j * 90, 14, 74 + j * 90, 14, style, ink, (axis2 || cycle) ? null : legendStroke);
    marker(draw, 66 + j * 90, 14, mk, 3);
    push(draw, ['text', 112 + j * 90, 14, 70, name]);
  });
  if (colourBar || colourMap) {
    for (let i = 0; i < 4; i++) shadeCell(draw, 392, 52 + i * 28, 410, 76 + i * 28, i / 3);
    push(draw, ['text', 400, 168, 28, fmt(yMin)]);
    push(draw, ['text', 400, 44, 28, fmt(yMax)]);
    push(draw, ['text', 368, 106, 36, fmt(yMin + (yMax - yMin) / 2)]);
    if (kind === 'mesh') push(draw, ['text', 424, 106, 36, 'value']);
  }
  const cats = symbolicY ? null : curves[0]?.points?.map(p => p[2]).filter(name => typeof name === 'string' && name);
  if (cats?.length) cats.forEach((name, i) => {
    const x = X(curves[0].points[i][0]);
    if (Number.isFinite(x)) push(draw, ['text', Math.round(x), 196, 40, String(name)]);
  });
  if (fit && curves[0]) {
    const {slope, intercept} = linearFit(curves[0].points);
    dashLine(draw, X(xMin), Y(slope * xMin + intercept), X(xMax), Y(slope * xMax + intercept), 'dashed');
    push(draw, ['text', 320, 28, 96, 'fit ' + fmt(slope) + 'x+' + fmt(intercept)]);
  }
  for (const spec of errors) {
    const named = spec.trim().split(/[,\s]+/);
    const parts = named.map(Number);
    if (parts.length >= 3 && parts.every(Number.isFinite)) {
      const [x, y, e, ex] = parts;
      const px = Math.round(X(x));
      push(draw, ['line', px, Math.round(Y(y - e)), px, Math.round(Y(y + e))]);
      push(draw, ['line', px - 3, Math.round(Y(y - e)), px + 3, Math.round(Y(y - e))]);
      push(draw, ['line', px - 3, Math.round(Y(y + e)), px + 3, Math.round(Y(y + e))]);
      if (Number.isFinite(ex)) {
        const yPix = Math.round(Y(y));
        push(draw, ['line', Math.round(X(x - ex)), yPix, Math.round(X(x + ex)), yPix]);
        push(draw, ['line', Math.round(X(x - ex)), yPix - 3, Math.round(X(x - ex)), yPix + 3]);
        push(draw, ['line', Math.round(X(x + ex)), yPix - 3, Math.round(X(x + ex)), yPix + 3]);
      }
    }
  }
  for (const [x, y, text] of annotations) {
    const px = Math.round(X(x)), py = Math.round(Y(y));
    push(draw, ['line', px, py, px + 12, py - 12]);
    push(draw, ['text', px + 28, py - 16, 80, text]);
  }

  if (!draw.length) throw Error('Empty plot drawing');
  return [n.heading(heading(locale, reference, form !== 'line' ? title : '')),
          n.drawing(width, height, fitCanvas(draw, width, height))];
}

function smithGamma(r, x) {
  const den = (r + 1) * (r + 1) + x * x;
  if (!den) return [NaN, NaN];
  return [(r * r + x * x - 1) / den, 2 * x / den];
}

function smithPoint(r, x, cx, cy, radius) {
  const [gr, gi] = smithGamma(r, x);
  return [cx + radius * gr, cy - radius * gi];
}

function drawArc(draw, cx, cy, radius, a0, a1, steps, inside) {
  let prev = null;
  for (let i = 0; i <= steps; i++) {
    const a = a0 + (a1 - a0) * i / steps;
    const x = cx + radius * Math.cos(a), y = cy - radius * Math.sin(a);
    if (inside && !inside(x, y)) {
      prev = null;
      continue;
    }
    if (prev) push(draw, ['grid', Math.round(prev[0]), Math.round(prev[1]), Math.round(x), Math.round(y)]);
    prev = [x, y];
  }
}

function drawSmith(draw, curves, style) {
  const cx = 200, cy = 112, radius = 78;
  const inside = (x, y) => (x - cx) * (x - cx) + (y - cy) * (y - cy) <= (radius + 1.5) * (radius + 1.5);
  drawArc(draw, cx, cy, radius, 0, 2 * Math.PI, 48);
  push(draw, ['grid', cx - radius, cy, cx + radius, cy]);
  for (const r of [0, 0.5, 1, 2]) {
    const center = cx + radius * (r / (r + 1));
    const rad = radius / (r + 1);
    drawArc(draw, center, cy, rad, 0, 2 * Math.PI, 36, inside);
    const label = smithPoint(r, 0, cx, cy, radius);
    push(draw, ['text', Math.round(label[0]), Math.round(cy + 10), 24, String(r)]);
  }
  for (const x of [0.5, 1, 2, -0.5, -1, -2]) {
    const centerY = cy - radius / x;
    const rad = Math.abs(radius / x);
    drawArc(draw, cx + radius, centerY, rad, 0, 2 * Math.PI, 36, inside);
    const tag = smithPoint(0.35, x, cx, cy, radius);
    const label = (x > 0 ? '+j' : '-j') + Math.abs(x);
    push(draw, ['text', Math.round(tag[0]), Math.round(tag[1]), 32, label]);
  }
  push(draw, ['text', cx + radius + 8, cy, 20, '0']);
  push(draw, ['text', cx, cy - radius - 8, 24, 'x']);
  push(draw, ['text', 200, 20, 80, 'Smith']);
  for (const [j, curve] of curves.entries()) {
    const dash = style.cycle ? ['solid', 'dashed', 'dotted'][j % 3] : style.lineStyle;
    let prev = null;
    for (const [r, x] of curve.points) {
      if (!Number.isFinite(r) || !Number.isFinite(x) || r < 0) {
        prev = null;
        continue;
      }
      const pt = smithPoint(r, x, cx, cy, radius);
      if (prev) dashLine(draw, prev[0], prev[1], pt[0], pt[1], dash);
      marker(draw, pt[0], pt[1], style.mark, 2);
      prev = pt;
    }
  }
}

function parseGroup(input, n) {
  const text = (input.form === 'line' ? input.title : input.body).trim();
  const panels = [];
  let current = [];
  for (const line of text.split(/\n+/)) {
    if (/^group\s*:/.test(line.trim())) {
      if (current.length) panels.push(current.join('\n'));
      current = [];
      continue;
    }
    current.push(line);
  }
  if (current.length) panels.push(current.join('\n'));
  if (panels.length < 2 || panels.length > 3) throw Error('Expected two or three grouped panels');
  const draw = [];
  const width = 200 * panels.length;
  panels.forEach((body, i) => {
    const panelLabels = {xlabel: '', ylabel: ''};
    for (const raw of body.split(/\n+/)) {
      const line = raw.trim();
      const m = /^(xlabel|ylabel)\s*:\s*(.+)$/.exec(line);
      if (m) panelLabels[m[1]] = m[2];
    }
    const nodes = parseExtended({...input, form: 'indent', title: '', body}, n);
    const drawing = nodes.find(node => node.type === 'drawing');
    if (!drawing) throw Error('Grouped panel produced no drawing');
    const parts = drawing.text.split('|');
    const shift = i * 200;
    for (const part of parts.slice(1)) {
      const tok = part.split(' ');
      const op = tok[0];
      const label = op === 'text' ? tok.slice(5).join(' ') : '';
      if (op === 'text' && (label === panelLabels.xlabel || label === panelLabels.ylabel)) continue;
      const nums = tok.slice(1, op === 'text' ? 4 : 5).map(Number);
      nums[0] = Math.min(width, Math.round(nums[0] * 0.48 + shift));
      if (op !== 'text') nums[2] = Math.min(width, Math.round(nums[2] * 0.48 + shift));
      if (op === 'text') {
        push(draw, ['text', nums[0], nums[1], Math.max(12, Math.round(nums[3] * 0.48)), label]);
      } else {
        push(draw, [op, nums[0], nums[1], nums[2], nums[3]]);
      }
    }
    push(draw, ['text', shift + 100, 12, 80, 'P' + (i + 1)]);
    if (panelLabels.xlabel) push(draw, ['text', shift + 100, 208, 80, panelLabels.xlabel]);
    if (panelLabels.ylabel) push(draw, ['text', shift + 8, 18, 60, panelLabels.ylabel]);
    if (i + 1 < panels.length) push(draw, ['grid', shift + 198, 28, shift + 198, 208]);
  });
  return [n.heading(heading(input.locale, input.reference, input.form !== 'line' ? input.title : '')),
          n.drawing(width, 220, fitCanvas(draw, width, 220))];
}

function parse3d(input, n) {
  const text = (input.form === 'line' ? input.title : input.body).trim();
  if (!/(^|\n)\s*(3d|mesh3d|surf)\b/.test(text) && !/\bz\s*:/.test(text)) return null;
  const labels = {};
  let source = 'x+y';
  let xr = [-2, 2], yr = [-2, 2], zr = null, ticksZ = null;
  for (const line of text.split(/\n+/)) {
    const s = line.trim();
    let m;
    if ((m = /^(xlabel|ylabel|zlabel)\s*:\s*(.+)$/.exec(s))) labels[m[1]] = m[2];
    else if ((m = /^legend\s*:\s*(.+)$/.exec(s))) labels.legend = m[1].split(',')[0].trim();
    else if ((m = /^x\s*:\s*(.+)$/.exec(s))) xr = bounds(m[1]);
    else if ((m = /^y\s*:\s*(.+)$/.exec(s))) yr = bounds(m[1]);
    else if ((m = /^z\s*:\s*(.+)$/.exec(s))) zr = bounds(m[1]);
    else if ((m = /^ticks\s+z\s*:\s*(.+)$/.exec(s))) {
      ticksZ = m[1].split(',').map(t => numeric(t.trim()));
    } else if (!/^(3d|mesh3d|surf)$/.test(s) && s) source = s.replace(/^(?:z|f\(x,y\))\s*=\s*/, '');
  }
  const fn = expression(source);
  const nx = 10, ny = 8;
  const samples = [];
  for (let j = 0; j <= ny; j++) for (let i = 0; i <= nx; i++) {
    const x = xr[0] + (xr[1] - xr[0]) * i / nx;
    const y = yr[0] + (yr[1] - yr[0]) * j / ny;
    // expression() currently binds the sampled abscissa as x; evaluate f(x)+y as a 2D stand-in
    // by temporarily using a two-argument rewrite: replace y with a numeric literal.
    const z = expression(source.replace(/\by\b/g, '(' + y + ')'))(x);
    samples.push({x, y, z});
  }
  const zs = samples.map(s => s.z).filter(Number.isFinite);
  if (!zs.length) throw Error('Function undefined on this domain');
  const z0 = zr ? zr[0] : Math.min(...zs), z1 = zr ? zr[1] : Math.max(...zs);
  const project = (x, y, z) => {
    const u = (x - xr[0]) / ((xr[1] - xr[0]) || 1);
    const v = (y - yr[0]) / ((yr[1] - yr[0]) || 1);
    const w = (z - z0) / ((z1 - z0) || 1);
    return [Math.round(70 + 220 * u + 70 * v), Math.round(170 - 90 * w - 40 * v)];
  };
  const draw = [];
  const fmt3d = v => String(Number(Number(v).toPrecision(4)));
  push(draw, ['line', 70, 170, 290, 170]);
  push(draw, ['line', 70, 170, 140, 130]);
  push(draw, ['line', 70, 170, 70, 70]);
  for (const tick of niceTicks(xr[0], xr[1]).ticks.slice(0, 5)) {
    const p = project(tick, yr[0], z0);
    push(draw, ['text', Math.round(p[0]), Math.round(p[1]) + 24, 28, fmt3d(tick)]);
  }
  const yTicks = niceTicks(yr[0], yr[1]).ticks.slice(0, 3);
  for (const tick of yTicks) {
    const p = project(xr[0], tick, z0);
    push(draw, ['text', Math.round(p[0]) + 14, Math.round(p[1]) - 10, 28, fmt3d(tick)]);
  }
  const zTickSpec = niceTicks(z0, z1, zr ? 5 : 4);
  const zTicks = ticksZ?.length ? ticksZ.filter(t => Number.isFinite(t) && t >= z0 - 1e-9 && t <= z1 + 1e-9)
    : (zr ? zTickSpec.ticks : zTickSpec.ticks.slice(0, 3));
  for (const tick of zTicks) {
    const p = project(xr[0], yr[0], tick);
    const labelY = Math.max(66, Math.min(174, Math.round(p[1])));
    push(draw, ['text', 18, labelY, 28, fmt3d(tick)]);
  }
  for (let j = 0; j <= ny; j++) {
    for (let i = 0; i < nx; i++) {
      const a = samples[j * (nx + 1) + i], b = samples[j * (nx + 1) + i + 1];
      if (Number.isFinite(a.z) && Number.isFinite(b.z)) {
        const p = project(a.x, a.y, a.z), q = project(b.x, b.y, b.z);
        push(draw, ['line', p[0], p[1], q[0], q[1]]);
      }
    }
  }
  for (let i = 0; i <= nx; i++) {
    for (let j = 0; j < ny; j++) {
      const a = samples[j * (nx + 1) + i], b = samples[(j + 1) * (nx + 1) + i];
      if (Number.isFinite(a.z) && Number.isFinite(b.z)) {
        const p = project(a.x, a.y, a.z), q = project(b.x, b.y, b.z);
        push(draw, ['line', p[0], p[1], q[0], q[1]]);
      }
    }
  }
  if (labels.xlabel) push(draw, ['text', 206, 198, 80, labels.xlabel]);
  if (labels.ylabel) {
    const ya = project(xr[0], yr[0], z0);
    const yb = project(xr[0], yr[1], z0);
    const mx = Math.round((ya[0] + yb[0]) / 2);
    const my = Math.round((ya[1] + yb[1]) / 2);
    push(draw, ['text', mx - 44, my + 36, 36, labels.ylabel]);
  }
  if (labels.zlabel) push(draw, ['text', 6, 78, 36, labels.zlabel]);
  if (labels.legend) {
    push(draw, ['line', 300, 12, 316, 12]);
    push(draw, ['text', 350, 14, 72, labels.legend]);
  }
  return [n.heading(heading(input.locale, input.reference, input.form !== 'line' ? input.title : '')),
          n.drawing(400, 210, fitCanvas(draw, 400, 210))];
}

const plotCommand = {
  label: 'Plot', counter: 'plot', document: true,
  parse(input, n) {
    const text = (input.form === 'line' ? input.title : input.body);
    if (/^group\s*:/m.test(text)) return parseGroup(input, n);
    const three = parse3d(input, n);
    if (three) return three;
    if (isLegacyPlot(input.form, input.title, input.body)) {
      const source = (input.form === 'line' ? input.title : input.body).trim();
      const functions = source.split(/\n+/).map(s => s.trim()).filter(s =>
        s && !/^(xlabel|ylabel)\s*:/.test(s) && !/^[xy]\s*:/.test(s) && !/^exclude\s*:/.test(s));
      if (functions.length <= 2) return parseLegacy(input, n);
    }
    return parseExtended(input, n);
  }
};

export default {
  plot: plotCommand,
  axis: {...plotCommand, label: 'Axis'}
};
