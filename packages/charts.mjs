import {heading} from './i18n.mjs';

const chartFillRgb = {
  crimson: '185,28,28', navy: '29,78,216', teal: '18,107,135', green: '22,163,74'
};
const chartStrokeRgb = {
  crimson: '185,28,28', navy: '29,78,216', teal: '18,107,135', green: '22,163,74'
};

// Bound the tick count even when the data are nearly constant at a large offset.
function numericAxis(values, start, end) {
  let min = Math.min(...values), max = Math.max(...values);
  if (min === max) {
    const radius = Math.abs(min) * .1 || 1;
    min -= radius;
    max += radius;
  }
  const rough = (max - min) / 4;
  const unit = 10 ** Math.floor(Math.log10(rough));
  const step = unit * [1, 2, 2.5, 5, 10].find(factor => factor * unit >= rough);
  const low = Math.floor(min / step), high = Math.ceil(max / step);
  if (!Number.isSafeInteger(low) || !Number.isSafeInteger(high) || high <= low || high - low > 6)
    throw Error('Scatter range requires rescaling');
  const ticks = Array.from({length: high - low + 1}, (_, i) => (low + i) * step);
  const names = ticks.map(value => String(Number(value.toPrecision(10))));
  if (new Set(names).size !== names.length) throw Error('Scatter ticks require rescaling');
  const project = value => Math.round(start + (end - start) * (value / step - low) / (high - low));
  return {project, ticks: ticks.map((v, i) => [project(v), names[i]])};
}

function logAxis(values, start, end) {
  if (values.some(value => !(value > 0)))
    throw Error('Logarithmic scatter coordinates must be positive');
  const logs = values.map(value => Math.log10(value));
  let low = Math.min(...logs), high = Math.max(...logs);
  if (low === high) {
    if (Math.min(...values) !== Math.max(...values)) throw Error('Scatter range requires rescaling');
    low -= 1;
    high += 1;
  }
  const narrow = high - low < 1;
  if (!narrow) {
    low = Math.floor(low);
    high = Math.ceil(high);
  }
  const count = narrow ? 4 : Math.min(5, high - low);
  const position = exponent => {
    const span = high - low || 1;
    const t = (exponent - low) / span;
    return Math.round(start + (end - start) * (0.06 + 0.88 * t));
  };
  const ticks = Array.from({length: count + 1}, (_, i) => {
    const exponent = low + (narrow ? i * (high - low) / count : Math.round(i * (high - low) / count));
    const label = !narrow && Math.abs(exponent) > 3 ? '1e' + exponent
      : String(Number((10 ** exponent).toPrecision(4)));
    return [position(exponent), label];
  });
  if (new Set(ticks.map(t => t[1])).size !== ticks.length)
    throw Error('Scatter ticks require rescaling');
  return {project: value => position(Math.log10(value)), ticks};
}

function scatter(points, comparison, n, scale) {
  const xs = points.map(([token]) => {
    const value = Number(token);
    if (!/^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(token) ||
        !Number.isFinite(value) || Math.abs(value) > 1e100)
      throw Error('Expected numeric scatter coordinate: ' + token);
    return value;
  });
  const ys = points.map(point => point[1]);
  const horizontal = scale === 'log-x' || scale === 'log-log' ? logAxis : numericAxis;
  const vertical = scale === 'log-y' || scale === 'log-log' ? logAxis : numericAxis;
  const x = horizontal(xs, 64, 368);
  const y = vertical(comparison ? ys.concat(comparison.values) : ys, 158, 16);
  const draw = [];
  for (const [pos, label] of x.ticks)
    draw.push(['grid', pos, 16, pos, 158], ['text', pos, 174, 48, label]);
  for (const [pos, label] of y.ticks)
    draw.push(['grid', 64, pos, 368, pos], ['text', 29, pos, 54, label]);
  draw.push(['line', 64, 16, 64, 158], ['line', 64, 158, 368, 158]);
  function marks(values, kind, radius) {
    values.forEach((v, i) => {
      const a = x.project(xs[i]), b = y.project(v);
      draw.push([kind, a - radius, b - radius, a + radius, b + radius]);
    });
  }
  if (comparison) {
    marks(comparison.values, 'diamond', 6);
    draw.push(['fill', 55, 195, 63, 203], ['text', 140, 199, 142, comparison.keys[0]],
              ['diamond', 224, 193, 236, 205], ['text', 310, 199, 142, comparison.keys[1]]);
  }
  marks(ys, 'fill', 3);
  return n.drawing(400, comparison ? 214 : 188, draw);
}

function looksExtended(body) {
  return /^(xlabel|ylabel|legend|ticks|fit|error|annotate|mark|style|colour|color|smooth|const|comb|cycle|clip|axis|y2|break|file|expression)\b/m.test(body) ||
    /±|\+\/-/.test(body) || /from\s+#[\w:.-]+\s*:.+->.+,.*,/.test(body);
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

function hatchRect(draw, x0, y0, x1, y1) {
  const left = Math.min(x0, x1), right = Math.max(x0, x1);
  const top = Math.min(y0, y1), bottom = Math.max(y0, y1);
  for (let x = left; x <= right && draw.length < 500; x += 5)
    push(draw, ['line', x, bottom, x, top]);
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
  }
  draw.push(item);
}

function dash(draw, x0, y0, x1, y1, style, strokeRgb = null) {
  x0 = Math.round(x0); y0 = Math.round(y0); x1 = Math.round(x1); y1 = Math.round(y1);
  if (!style || style === 'solid') {
    if (strokeRgb) push(draw, ['rgbline', x0, y0, x1, y1, strokeRgb]);
    else push(draw, ['line', x0, y0, x1, y1]);
    return;
  }
  const dx = x1 - x0, dy = y1 - y0, len = Math.hypot(dx, dy) || 1;
  const on = style === 'dotted' ? 2 : 6, off = 3;
  let dist = 0, onSeg = true;
  while (dist < len && draw.length < 510) {
    const next = Math.min(len, dist + (onSeg ? on : off));
    if (onSeg) {
      const a = dist / len, b = next / len;
      const ax = Math.round(x0 + dx * a), ay = Math.round(y0 + dy * a);
      const bx = Math.round(x0 + dx * b), by = Math.round(y0 + dy * b);
      if (strokeRgb) push(draw, ['rgbline', ax, ay, bx, by, strokeRgb]);
      else push(draw, ['line', ax, ay, bx, by]);
    }
    dist = next;
    onSeg = !onSeg;
  }
}

function markAt(draw, x, y, kind) {
  x = Math.round(x); y = Math.round(y);
  if (kind === 'none') return;
  if (kind === 'square' || kind === 'box') push(draw, ['box', x - 3, y - 3, x + 3, y + 3]);
  else if (kind === 'diamond') push(draw, ['diamond', x - 4, y - 4, x + 4, y + 4]);
  else if (kind === 'circle' || kind === 'dot') push(draw, ['circle', x - 3, y - 3, x + 3, y + 3]);
  else push(draw, ['fill', x - 3, y - 3, x + 3, y + 3]);
}

function catmullRom(points, samples = 5) {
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

function parseNumber(token) {
  const value = Number(token);
  if (!/^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(token) || !Number.isFinite(value) || Math.abs(value) > 1e100)
    throw Error('Expected numeric value: ' + token);
  return value;
}

function readColumns(readTable, readTableGroups, source) {
  const [head, ...data] = readTable(source[1]);
  const groups = readTableGroups(source[1]);
  const qualified = groups?.map((group, i) => group + '.' + head[i]) || [];
  function column(key) {
    const names = head.includes(key) ? head : qualified;
    const index = names.indexOf(key);
    if (index < 0 || index !== names.lastIndexOf(key))
      throw Error('Expected one column named ' + key + ' in #' + source[1]);
    return index;
  }
  const x = column(source[2]);
  const keys = source[3].split(',').map(name => name.trim());
  if (!keys.length || keys.length > 8 || keys.some(key => !key)) throw Error('Expected 1 to 8 value columns');
  const indices = keys.map(column);
  if (new Set(indices).size !== indices.length) throw Error('Duplicate series column');
  const series = indices.map(index => data.map(row => {
    if (!row[x] || !/^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(row[index]))
      throw Error('Expected category and numeric value in #' + source[1]);
    return parseNumber(row[index]);
  }));
  return {labels: data.map(row => row[x]), keys, series};
}

function parseBody(kind, input) {
  let body = input.body;
  const meta = {
    scale: 'linear', xlabel: '', ylabel: '', legend: [], ticks: null,
    fit: false, mark: kind === 'scatter' ? 'circle' : 'circle',
    style: 'solid', treatment: 'solid', cycle: false, axis: 'left',
    errors: [], notes: [], y2: null
  };
  const kept = [];
  for (const raw of body.trim().split('\n')) {
    const line = raw.trim();
    if (!line) continue;
    let m;
    if ((m = /^scale\s*:\s*(\S+)$/i.exec(line))) {
      meta.scale = m[1].toLowerCase();
      if (!['linear', 'log-x', 'log-y', 'log-log'].includes(meta.scale))
        throw Error('Expected scatter scale: linear, log-x, log-y or log-log');
      continue;
    }
    if ((m = /^(xlabel|ylabel)\s*:\s*(.+)$/.exec(line))) {
      if (m[2].length > 48) throw Error('Axis label too long');
      meta[m[1]] = m[2];
      continue;
    }
    if ((m = /^legend\s*:\s*(.+)$/.exec(line))) {
      meta.legend = m[1].split(',').map(s => s.trim()).filter(Boolean);
      continue;
    }
    if ((m = /^ticks\s*:\s*(.+)$/.exec(line))) {
      meta.ticks = m[1].split(',').map(s => s.trim());
      continue;
    }
    if (/^fit(?:\s*:\s*linear)?$/.test(line)) {
      meta.fit = true;
      continue;
    }
    if ((m = /^mark\s*:\s*(\w+)$/.exec(line))) {
      meta.mark = m[1];
      if (!['circle', 'square', 'box', 'diamond', 'none', 'dot'].includes(meta.mark))
        throw Error('Expected mark circle, square, diamond or none');
      continue;
    }
    if ((m = /^style\s*:\s*(\w+)$/.exec(line))) {
      const named = {
        scientific: {mark: 'circle', style: 'solid', axis: 'box'},
        marks: {mark: 'square', style: 'solid', axis: 'box'},
        dense: {mark: 'none', style: 'solid', axis: 'box'},
        report: {mark: 'diamond', style: 'dashed', cycle: true}
      };
      if (named[m[1]]) Object.assign(meta, named[m[1]]);
      else if (['solid', 'dashed', 'dotted'].includes(m[1])) meta.style = m[1];
      else throw Error('Expected style solid, dashed, dotted, scientific, marks, dense or report');
      continue;
    }
    if ((m = /^(?:treatment|colour|color)\s*:\s*(\w+)$/.exec(line))) {
      if (['solid', 'outline', 'hatch', 'dot'].includes(m[1])) meta.treatment = m[1];
      else if (['teal', 'blue', 'navy', 'gray', 'grey', 'black', 'cyan', 'green', 'gold', 'orange', 'red', 'crimson'].includes(m[1]))
        meta.colour = m[1];
      else throw Error('Expected a chart colour or treatment');
      continue;
    }
    if (/^cycle\s*(?::\s*on)?$/.test(line)) {
      meta.cycle = true;
      continue;
    }
    if ((m = /^axis\s*:\s*(box|left)$/.exec(line))) {
      meta.axis = m[1];
      continue;
    }
    if ((m = /^annotate\s+(.+)$/.exec(line))) {
      meta.notes.push(m[1]);
      continue;
    }
    if ((m = /^error\s+(.+)$/.exec(line))) {
      meta.errors.push(m[1]);
      continue;
    }
    kept.push(line);
  }
  return {meta, body: kept.join('\n')};
}

function extent(values) {
  const min = Math.min(0, ...values), max = Math.max(0, ...values);
  const rough = (max - min || 1) / 4, unit = 10 ** Math.floor(Math.log10(rough));
  if (!unit) throw Error('Values too small to plot');
  const step = unit * [1, 2, 2.5, 5, 10].find(x => x * unit >= rough);
  const low = Math.floor(min / step), high = Math.ceil((max || (!min ? 1 : 0)) / step);
  return {min, max, step, low, high};
}

function drawAxes(draw, labels, values, meta, heightBase) {
  const tickNums = meta.ticks ? meta.ticks.map(v => Number(v)).filter(Number.isFinite) : [];
  const scaleValues = tickNums.length ? values.concat(tickNums) : values;
  const {step, low, high} = extent(scaleValues);
  const y = v => Math.round(134 - 106 * (v / step - low) / (high - low));
  const fmt = v => String(Number(v.toPrecision(4)));
  const ticks = meta.ticks ? meta.ticks.map(v => Number.isFinite(Number(v)) ? Number(v) : v)
    : Array.from({length: high - low + 1}, (_, i) => step * (low + i));
  let lastLabelY = -Infinity;
  for (const v of ticks) {
    if (!Number.isFinite(v)) {
      push(draw, ['text', 21, y(0), 38, String(v)]);
      continue;
    }
    let yy = Math.max(24, Math.min(134, y(v)));
    if (yy - lastLabelY < 12) yy = Math.min(134, lastLabelY + 12);
    lastLabelY = yy;
    push(draw, ['grid', 44, yy, 396, yy]);
    push(draw, ['text', 21, yy, 38, fmt(v)]);
  }
  push(draw, ['line', 44, y(0), 396, y(0)]);
  push(draw, ['line', 44, 24, 44, 134]);
  if (meta.axis === 'box') {
    push(draw, ['line', 396, 24, 396, 134]);
    push(draw, ['line', 44, 24, 396, 24]);
    if (labels.length) {
      const pitch = 348 / labels.length;
      for (let i = 0; i < labels.length; i++) {
        const cx = Math.round(44 + (i + 0.5) * pitch);
        push(draw, ['grid', cx, 24, cx, 134]);
      }
    }
  }
  if (meta.ylabel) push(draw, ['text', 18, 14, 70, meta.ylabel]);
  if (meta.xlabel) push(draw, ['text', 220, heightBase - 8, 140, meta.xlabel]);
  return y;
}

function extendedChart(kind, input, n) {
  const {meta, body} = parseBody(kind, input);
  const source = /^from\s+#([\w:.-]+?)\s*:\s*(.+?)\s*->\s*(.+)$/.exec(body.trim());
  let labels = [], keys = [], series = [];
  if (source) {
    const table = readColumns(input.readTable, input.readTableGroups, source);
    labels = table.labels;
    keys = table.keys;
    series = table.series;
  } else {
    const rows = body.trim().split(/\n+/).filter(Boolean);
    if (!rows.length) throw Error('Expected chart rows');
    const parsed = rows.map((line, i) => {
      if ((kind === 'hist' || kind === 'boxplot') && /^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(line.trim()))
        return {name: String(i + 1), value: parseNumber(line.trim()), error: null, extra: ''};
      const m = /^(.+?)(?:\s*[:|,]\s*|\s+)([+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?)(?:\s*(?:±|\+\/-)\s*([+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?))?(?:\s+(.+))?$/i.exec(line.trim());
      if (!m) throw Error('Expected label: number in ' + line);
      return {name: m[1].trim(), value: parseNumber(m[2]), error: m[3] ? parseNumber(m[3]) : null, extra: m[4] || ''};
    });
    labels = parsed.map(p => p.name);
    series = [parsed.map(p => p.value)];
    keys = ['series'];
    parsed.forEach((p, i) => {
      if (p.error !== null) meta.errors.push(i + ' ' + p.value + ' ' + p.error);
    });
  }
  if (kind === 'scatter') {
    const points = labels.map((name, i) => [name, series[0][i]]);
    if (!points.length || points.length > 200) throw Error('Expected 1 to 200 scatter points');
  } else if (kind === 'hist' || kind === 'boxplot') {
    if (!series[0].length) throw Error('Expected values');
  } else if (labels.length < (kind === 'line' || kind === 'smooth' || kind === 'const' || kind === 'comb' ? 2 : 1) || labels.length > 24)
    throw Error('Expected up to 24 categories');
  if (series.length > 8) throw Error('Expected at most 8 series');

  const draw = [];
  const height = meta.xlabel || series.length > 1 || meta.legend.length ? 210 : 188;
  const all = series.flat();

  if (kind === 'hist') {
    const values = series[0];
    const bins = Math.min(10, Math.max(3, Math.round(Math.sqrt(values.length))));
    const lo = Math.min(...values), hi = Math.max(...values);
    const counts = Array.from({length: bins}, () => 0);
    for (const v of values) counts[Math.min(bins - 1, Math.floor((v - lo) / ((hi - lo) || 1) * bins))]++;
    const maxC = Math.max(...counts, 1);
    const y = drawAxes(draw, labels, [0, maxC], meta, height);
    counts.forEach((c, i) => {
      const x0 = 50 + 330 * i / bins, x1 = 50 + 330 * (i + 1) / bins;
      push(draw, ['fill', Math.round(x0) + 1, y(c), Math.round(x1) - 1, y(0)]);
      const aBin = lo + (hi - lo) * i / bins, bBin = lo + (hi - lo) * (i + 1) / bins;
      const fmt = v => String(Number(v.toPrecision(3)));
      push(draw, ['text', Math.round((x0 + x1) / 2), 158, Math.max(28, Math.round(x1 - x0) - 2), fmt(aBin) + '-' + fmt(bBin)]);
    });
  } else if (kind === 'boxplot') {
    const y = drawAxes(draw, labels, all, meta, height);
    series.forEach((vals, j) => {
      const sorted = [...vals].sort((a, b) => a - b);
      const q = p => sorted[Math.min(sorted.length - 1, Math.floor(p * (sorted.length - 1)))];
      const x = Math.round(70 + 280 * (j + 0.5) / series.length);
      push(draw, ['line', x, y(sorted[0]), x, y(sorted.at(-1))]);
      push(draw, ['box', x - 12, Math.min(y(q(0.25)), y(q(0.75))), x + 12, Math.max(y(q(0.25)), y(q(0.75)))]);
      push(draw, ['line', x - 12, y(q(0.5)), x + 12, y(q(0.5))]);
      push(draw, ['text', x, 158, 60, keys[j] || labels[j] || 'box']);
    });
  } else if (kind === 'quiver') {
    const rows = body.trim().split(/\n+/).filter(Boolean);
    const vecs = rows.map(line => {
      const nums = line.split(/[,\s]+/).filter(Boolean).map(parseNumber);
      if (nums.length !== 4) throw Error('Expected quiver x y u v');
      return nums;
    });
    const xs = vecs.flatMap(v => [v[0], v[0] + v[2]]);
    const ys = vecs.flatMap(v => [v[1], v[1] + v[3]]);
    const xAx = numericAxis(xs, 64, 368);
    const yAx = numericAxis(ys, 158, 16);
    for (const [pos, label] of xAx.ticks) {
      push(draw, ['grid', pos, 16, pos, 158]);
      push(draw, ['text', pos, 174, 48, label]);
    }
    for (const [pos, label] of yAx.ticks) {
      push(draw, ['grid', 64, pos, 368, pos]);
      push(draw, ['text', 29, pos, 54, label]);
    }
    push(draw, ['line', 64, 16, 64, 158]);
    push(draw, ['line', 64, 158, 368, 158]);
    if (meta.xlabel) push(draw, ['text', 216, height - 8, 80, meta.xlabel]);
    if (meta.ylabel) push(draw, ['text', 18, 14, 70, meta.ylabel]);
    for (const [x, y, u, v] of vecs) {
      const x0 = xAx.project(x), y0 = yAx.project(y), x1 = xAx.project(x + u), y1 = yAx.project(y + v);
      push(draw, ['circle', x0 - 2, y0 - 2, x0 + 2, y0 + 2]);
      push(draw, ['line', x0, y0, x1, y1]);
      const ang = Math.atan2(y0 - y1, x1 - x0);
      push(draw, ['line', x1, y1, Math.round(x1 - 6 * Math.cos(ang - 0.4)), Math.round(y1 + 6 * Math.sin(ang - 0.4))]);
      push(draw, ['line', x1, y1, Math.round(x1 - 6 * Math.cos(ang + 0.4)), Math.round(y1 + 6 * Math.sin(ang + 0.4))]);
    }
  } else if (kind === 'scatter') {
    const xs = labels.map(token => parseNumber(String(token)));
    const ys = series[0];
    const compare = series.length === 2 ? series[1] : null;
    const xnums = xs.every(v => Number.isFinite(v)) ? xs : labels.map((_, i) => i);
    const horizontal = meta.scale === 'log-x' || meta.scale === 'log-log' ? logAxis : numericAxis;
    const vertical = meta.scale === 'log-y' || meta.scale === 'log-log' ? logAxis : numericAxis;
    const xAx = horizontal(xnums, 64, 368);
    const yAx = vertical(compare ? ys.concat(compare) : ys, 158, 16);
    for (const [pos, label] of xAx.ticks) {
      push(draw, ['grid', pos, 16, pos, 158]);
      push(draw, ['text', pos, 174, 48, label]);
    }
    const logYAxis = meta.scale === 'log-y' || meta.scale === 'log-log';
    for (const [pos, label] of yAx.ticks) {
      push(draw, ['grid', 64, pos, 368, pos]);
      push(draw, ['text', 36, pos, 48, label]);
    }
    push(draw, ['line', 64, 16, 64, 158]);
    push(draw, ['line', 64, 158, 368, 158]);
    if (meta.xlabel) push(draw, ['text', 216, height - 8, 80, meta.xlabel]);
    if (meta.ylabel) push(draw, ['text', logYAxis ? 20 : 18, logYAxis ? 78 : 14, 56, meta.ylabel]);
    ys.forEach((v, i) => markAt(draw, xAx.project(xnums[i]), yAx.project(v), meta.mark));
    if (compare) compare.forEach((v, i) => markAt(draw, xAx.project(xnums[i]), yAx.project(v), 'square'));
    if (meta.fit && !compare) {
      const xmin = Math.min(...xnums), xmax = Math.max(...xnums);
      const npts = xs.length;
      const sx = xnums.reduce((s, x) => s + x, 0), sy = ys.reduce((s, y) => s + y, 0);
      const sxx = xnums.reduce((s, x) => s + x * x, 0), sxy = xnums.reduce((s, x, i) => s + x * ys[i], 0);
      const den = npts * sxx - sx * sx;
      if (!den) throw Error('Regression needs varying x');
      const slope = (npts * sxy - sx * sy) / den, intercept = (sy - slope * sx) / npts;
      dash(draw, xAx.project(xmin), yAx.project(slope * xmin + intercept),
           xAx.project(xmax), yAx.project(slope * xmax + intercept), 'dashed');
    }
  } else {
    const stacked = kind === 'stacked';
    const totals = labels.map((_, i) => series.reduce((s, row) => s + row[i], 0));
    const y = drawAxes(draw, labels, stacked ? totals : all, meta, height);
    const pitch = 348 / labels.length;
    const x = i => Math.round(46 + (i + 0.5) * pitch);
    const styles = ['solid', 'dashed', 'dotted'];
    const marks = ['circle', 'square', 'diamond'];
    if (kind === 'area') {
      series.forEach((row, j) => {
        for (let i = 1; i < row.length; i++) {
          const x0 = x(i - 1), x1 = x(i), y0 = y(row[i - 1]), y1 = y(row[i]), base = y(0);
          const steps = Math.max(4, Math.round((x1 - x0) / 6));
          for (let s = 0; s < steps && draw.length < 500; s++) {
            const t = (s + 0.5) / steps;
            const px = Math.round(x0 + (x1 - x0) * t);
            const py = Math.round(y0 + (y1 - y0) * t);
            const yTop = Math.min(py, base), yBot = Math.max(py, base);
            push(draw, ['fill', px, yTop, px + 1, yBot]);
            if (meta.treatment === 'hatch' && yBot > yTop)
              for (let hx = px; hx <= px + 1 && draw.length < 500; hx += 1)
                push(draw, ['line', hx, yBot, hx, yTop]);
          }
          dash(draw, x0, y0, x1, y1, meta.cycle ? styles[j % 3] : meta.style);
        }
        row.forEach((value, i) => {
          if (!j) push(draw, ['text', x(i), 158, Math.floor(pitch) - 3, labels[i]]);
        });
      });
    } else if (stacked) {
      labels.forEach((_, i) => {
        let acc = 0;
        series.forEach((row, j) => {
          const y0 = y(acc), y1 = y(acc + row[i]);
          acc += row[i];
          const w = Math.min(22, Math.round(pitch * 0.4));
          push(draw, [j % 2 ? 'box' : 'fill', x(i) - w, Math.min(y0, y1), x(i) + w, Math.max(y0, y1)]);
        });
        push(draw, ['text', x(i), 158, Math.floor(pitch) - 3, labels[i]]);
      });
    } else {
      series.forEach((row, j) => {
        const style = meta.cycle ? styles[j % 3] : meta.style;
        const mk = meta.cycle ? marks[j % 3] : meta.mark;
        const strokeRgb = (!meta.cycle && j === 0 && meta.colour && chartStrokeRgb[meta.colour])
          ? chartStrokeRgb[meta.colour] : null;
        if (kind === 'line' || kind === 'smooth' || kind === 'const' || kind === 'comb') {
          for (let i = 1; i < row.length; i++) {
            if (kind === 'const') {
              dash(draw, x(i - 1), y(row[i - 1]), x(i), y(row[i - 1]), style, strokeRgb);
              dash(draw, x(i), y(row[i - 1]), x(i), y(row[i]), style, strokeRgb);
            } else if (kind === 'comb') dash(draw, x(i - 1), y(0), x(i - 1), y(row[i - 1]), style, strokeRgb);
            else if (kind === 'smooth') {
              /* catmullRom drawn once per series below */
            } else dash(draw, x(i - 1), y(row[i - 1]), x(i), y(row[i]), style, strokeRgb);
          }
          if (kind === 'smooth') {
            const pts = row.map((value, idx) => [x(idx), y(value)]);
            const dense = catmullRom(pts, 5);
            for (let k = 1; k < dense.length; k++)
              dash(draw, dense[k - 1][0], dense[k - 1][1], dense[k][0], dense[k][1], style, strokeRgb);
          }
          if (kind === 'comb') dash(draw, x(row.length - 1), y(0), x(row.length - 1), y(row.at(-1)), style, strokeRgb);
        }
        row.forEach((value, i) => {
          const mid = x(i), top = y(value);
          if (kind === 'bars') {
            const w = Math.min(18, Math.round(pitch * 0.28 / Math.max(1, series.length)));
            const left = mid + (j - (series.length - 1) / 2) * (w * 2 + 1) - w;
            const op = meta.treatment === 'outline' || j ? 'box' : 'fill';
            if (value) {
              const x0 = Math.round(left), y0 = Math.min(top, y(0)), x1 = Math.round(left + w * 2), y1 = Math.max(top, y(0));
              const rgb = (!j && meta.colour && chartFillRgb[meta.colour]) ? chartFillRgb[meta.colour] : null;
              if (rgb && op === 'fill') push(draw, ['rgbfill', x0, y0, x1, y1, rgb]);
              else push(draw, [op, x0, y0, x1, y1]);
              if (meta.treatment === 'hatch' && op === 'fill' && y1 > y0) hatchRect(draw, x0, y0, x1, y1);
            }
          } else markAt(draw, mid, top, mk);
          if (!j) push(draw, ['text', mid, 158, Math.floor(pitch) - 3, labels[i]]);
        });
      });
    }
    if (meta.fit && (kind === 'line' || kind === 'smooth') && series[0]?.length >= 2) {
      const row = series[0];
      const xnums = labels.map((lab, i) => {
        const v = Number(lab);
        return Number.isFinite(v) ? v : i;
      });
      const npts = row.length;
      const sx = xnums.reduce((s, x) => s + x, 0), sy = row.reduce((s, y) => s + y, 0);
      const sxx = xnums.reduce((s, x) => s + x * x, 0), sxy = xnums.reduce((s, x, i) => s + x * row[i], 0);
      const den = npts * sxx - sx * sx;
      if (den) {
        const slope = (npts * sxy - sx * sy) / den, intercept = (sy - slope * sx) / npts;
        const y0 = slope * xnums[0] + intercept, y1 = slope * xnums.at(-1) + intercept;
        dash(draw, x(0), y(y0), x(npts - 1), y(y1), 'dashed');
        const label = v => String(Number(v.toPrecision(3)));
        const fitY = meta.notes.length ? 42 : 28;
        push(draw, ['text', 248, fitY, 130, 'fit ' + label(slope) + 'x+' + label(intercept)]);
      }
    }
  }

  for (const spec of meta.errors) {
    const nums = spec.split(/[,\s]+/).map(Number);
    if (nums.length >= 3 && nums.every(Number.isFinite)) {
      const y = draw._y;
    }
  }
  // Error bars and notes use category positions after the main axes exist.
  if (meta.errors.length && kind !== 'scatter' && kind !== 'quiver') {
    const y = v => {
      const {step, low, high} = extent(all);
      return Math.round(134 - 106 * (v / step - low) / (high - low));
    };
    const pitch = 348 / Math.max(1, labels.length);
    const x = i => Math.round(46 + (i + 0.5) * pitch);
    for (const spec of meta.errors) {
      const parts = spec.split(/[,\s]+/);
      let idx = labels.indexOf(parts[0]);
      let value, err;
      if (idx >= 0 && parts.length >= 3) {
        value = Number(parts[1]);
        err = Number(parts[2]);
      } else if (parts.length >= 3) {
        idx = Number(parts[0]);
        value = Number(parts[1]);
        err = Number(parts[2]);
      }
      if (idx >= 0 && Number.isFinite(value) && Number.isFinite(err)) {
        const px = x(idx);
        push(draw, ['line', px, y(value - err), px, y(value + err)]);
        push(draw, ['line', px - 3, y(value - err), px + 3, y(value - err)]);
        push(draw, ['line', px - 3, y(value + err), px + 3, y(value + err)]);
      }
    }
  }
  meta.notes.forEach((note, i) => push(draw, ['text', 56, 24 + i * 14, 168, note]));
  const legend = meta.legend.length ? meta.legend : (series.length > 1 ? keys.filter(name => name !== meta.ylabel) : []);
  legend.forEach((name, j) => {
    const x0 = 50 + j * 80, y0 = height - 22, x1 = 60 + j * 80, y1 = height - 12;
    const rgb = (j === 0 && meta.colour && chartFillRgb[meta.colour]) ? chartFillRgb[meta.colour] : null;
    const stroke = (j === 0 && meta.colour && chartStrokeRgb[meta.colour]) ? chartStrokeRgb[meta.colour] : null;
    const strokeLegend = stroke && ['line', 'smooth', 'const', 'comb', 'stairs'].includes(kind);
    if (strokeLegend) push(draw, ['rgbline', x0, y0 + 5, x1, y0 + 5, stroke]);
    else if (rgb) push(draw, ['rgbfill', x0, y0, x1, y1, rgb]);
    else push(draw, [j ? 'box' : 'fill', x0, y0, x1, y1]);
    push(draw, ['text', 100 + j * 80, height - 17, 70, name]);
  });
  if (!draw.length) throw Error('Empty chart drawing');
  for (const item of draw) {
    item[1] = Math.max(0, Math.min(400, item[1]));
    item[2] = Math.max(0, Math.min(height, item[2]));
    if (item[0] === 'text') item[3] = Math.max(1, Math.min(400, item[3]));
    else {
      item[3] = Math.max(0, Math.min(400, item[3]));
      item[4] = Math.max(0, Math.min(height, item[4]));
    }
  }
  return [n.heading(heading(input.locale, input.reference, input.title)), n.drawing(400, height, draw)];
}

// Coordinates are in a local viewport. Only geometry and labels reach the reader.
function series(kind) {
  return {label: 'Chart', counter: 'chart', document: true,
    parse(input, n) {
      if (kind !== 'scatter' && kind !== 'line' && kind !== 'bars') return extendedChart(kind, input, n);
      if (looksExtended(input.body) || kind === 'line' && /from\s+#.+,.*,/.test(input.body))
        return extendedChart(kind, input, n);
      let body = input.body;
      let scale = 'linear';
      if (kind === 'scatter' && /^scale\s*:/i.test(body.trim())) {
        const lines = body.trim().split('\n');
        scale = lines.shift().split(/^[^:]*:/)[1].trim().toLowerCase();
        if (!['linear', 'log-x', 'log-y', 'log-log'].includes(scale))
          throw Error('Expected scatter scale: linear, log-x, log-y or log-log');
        body = lines.join('\n');
      }
      const source = /^from\s+#([\w:.-]+?)\s*:\s*(.+?)\s*->\s*(.+)$/.exec(body.trim());
      let rows = body.trim().split(/\n+/);
      let comparison, tablePoints;
      if (source) {
        const [head, ...data] = input.readTable(source[1]);
        const groups = input.readTableGroups(source[1]);
        const qualified = groups?.map((group, i) => group + '.' + head[i]) || [];
        function column(key) {
          const names = head.includes(key) ? head : qualified;
          const index = names.indexOf(key);
          if (index < 0 || index !== names.lastIndexOf(key))
            throw Error('Expected one column named ' + key + ' in #' + source[1]);
          return index;
        }
        const x = column(source[2]), select = source[3].trim();
        const keys = head.includes(select) || qualified.includes(select)
          ? [select] : select.split(',').map(name => name.trim());
        if (keys.length > 2 || keys.some(key => !key)) throw Error('Expected one or two value columns');
        const indices = keys.map(column);
        if (new Set(indices).size !== indices.length) throw Error('Duplicate series column');
        const series = indices.map(index => data.map(row => {
          if (!row[x] || !/^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(row[index]))
            throw Error('Expected category and numeric value in #' + source[1]);
          const value = Number(row[index]);
          if (!Number.isFinite(value) || Math.abs(value) > 1e100) throw Error('Chart value out of range');
          return value;
        }));
        tablePoints = data.map((row, i) => [row[x], series[0][i]]);
        if (keys.length === 2) comparison = {keys, values: series[1]};
      }
      const points = tablePoints || rows.map(line => {
        const m = /^(.+?)(?:\s*[:|,]\s*|\s+)([+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?)$/i.exec(line.trim());
        if (!m || !Number.isFinite(Number(m[2])) || Math.abs(Number(m[2])) > 1e100)
          throw Error('Expected label: number in ' + line);
        return [m[1].trim(), Number(m[2])];
      });
      if (kind === 'scatter') {
        if (!points.length || points.length > 200) throw Error('Expected 1 to 200 scatter points');
        return [n.heading(heading(input.locale, input.reference, input.title)), scatter(points, comparison, n, scale)];
      }
      if (points.length < (kind === 'line' ? 2 : 1) || points.length > 12) throw Error('Expected up to 12 categories and at least two points for a line');
      const values = points.map(p => p[1]);
      const extentValues = comparison ? values.concat(comparison.values) : values;
      const min = Math.min(0, ...extentValues), max = Math.max(0, ...extentValues);
      const rough = (max - min || 1) / 4, unit = 10 ** Math.floor(Math.log10(rough));
      if (!unit) throw Error('Values too small to plot');
      const step = unit * [1, 2, 2.5, 5, 10].find(x => x * unit >= rough);
      const low = Math.floor(min / step), high = Math.ceil((max || (!min ? 1 : 0)) / step);
      const y = v => Math.round(134 - 106 * (v / step - low) / (high - low));
      const pitch = 348 / points.length, x = i => Math.round(46 + (i + .5) * pitch);
      const draw = [];
      const fmt = v => String(Number(v.toPrecision(4)));
      for (let i = low; i <= high; i++) {
        const v = step * i;
        draw.push(['grid', 44, y(v), 396, y(v)], ['text', 21, y(v), 38, fmt(v)]);
      }
      draw.push(['line', 44, y(0), 396, y(0)]);
      if (comparison) {
        const datasets = [values, comparison.values];
        if (kind === 'line') for (const data of datasets) {
          for (let i = 1; i < data.length; i++)
            draw.push(['line', x(i - 1), y(data[i - 1]), x(i), y(data[i])]);
        }
        for (const k of (kind === 'line' ? [1, 0] : [0, 1])) {
          const data = datasets[k];
          const mark = k ? 'box' : 'fill';
          const keyX = 54 + 178 * k;
          draw.push([mark, keyX - 5, 178, keyX + 5, 188],
                    ['text', keyX + 84, 183, 148, comparison.keys[k]]);
          data.forEach((value, i) => {
            const mid = x(i), top = y(value);
            if (kind === 'line') {
              const r = k ? 5 : 3;
              draw.push([mark, mid - r, top - r, mid + r, top + r]);
            } else if (top !== y(0)) {
              const width = Math.min(28, Math.floor(pitch * .36));
              const left = mid + (k ? 1 : -width - 1);
              draw.push([mark, left, Math.min(y(0), top), left + width, Math.max(y(0), top)]);
            }
            if (!k) draw.push(['text', mid, 158, Math.floor(pitch) - 3, points[i][0]]);
          });
        }
      } else {
        if (kind === 'line') for (let i = 1; i < points.length; i++)
          draw.push(['line', x(i - 1), y(values[i - 1]), x(i), y(values[i])]);
        points.forEach(([name, v], i) => {
          const w = Math.min(25, Math.round(pitch * .29)), mid = x(i), top = y(v);
          if (kind === 'line') draw.push(['fill', mid - 3, top - 3, mid + 3, top + 3]);
          else if (v) draw.push(['fill', mid - w, Math.min(top, y(0)), mid + w, Math.max(top, y(0))]);
          draw.push(['text', mid, top + (v < 0 ? 11 : -10), Math.floor(pitch) - 3, fmt(v)],
                    ['text', mid, 161, Math.floor(pitch) - 3, name]);
        });
      }
      return [n.heading(heading(input.locale, input.reference, input.title)), n.drawing(400, comparison ? 198 : 174, draw)];
    }
  };
}

export default {
  bars: series('bars'), line: series('line'), scatter: series('scatter'),
  histogram: series('hist'), boxplot: series('boxplot'), comb: series('comb'),
  quiver: series('quiver'), stacked: series('stacked'), area: series('area'),
  smooth: series('smooth'), stairs: series('const')
};
