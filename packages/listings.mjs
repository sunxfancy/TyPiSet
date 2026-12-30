import {heading} from './i18n.mjs';

const languages = {
  c: {keywords: 'auto break case char const continue default do else enum extern for goto if int long register return short signed sizeof static struct switch typedef union unsigned void volatile while', comment: '//', block: ['/*','*/']},
  cpp: {keywords: 'alignas alignof auto bool break case catch char class const constexpr continue default delete do else enum explicit export extern false for friend goto if inline int long mutable namespace new noexcept nullptr operator private protected public register return short signed sizeof static struct switch template this throw true try typedef typename union unsigned using virtual void volatile while', comment: '//', block: ['/*','*/']},
  java: {keywords: 'abstract boolean break byte case catch class const continue default do else enum extends final finally for if implements import instanceof int interface long new package private protected public return short static strictfp super switch this throw throws try void volatile while true false null', comment: '//', block: ['/*','*/']},
  python: {keywords: 'and as assert async await break class continue def del elif else except False finally for from global if import in is lambda None nonlocal not or pass raise return True try while with yield', comment: '#', block: null},
  js: {keywords: 'async await break case catch class const continue debugger default delete do else export extends finally for function if import in instanceof let new return static super switch this throw try typeof var void while with yield true false null undefined', comment: '//', block: ['/*','*/']},
  tex: {keywords: 'begin end documentclass usepackage newcommand section subsection item label ref cite caption', comment: '%', block: null}
};
languages.javascript = languages.js;
languages['c++'] = languages.cpp;

const styles = {
  plain: {numbers: true, frame: false, columns: 1},
  boxed: {numbers: true, frame: true, columns: 1},
  ruled: {numbers: true, frame: 'ruled', columns: 1},
  plainnumbers: {numbers: false, frame: false, columns: 1}
};

const collected = [];
const indexWords = new Map();

function fail(message) { throw Error(message); }

function parseOptions(title) {
  const options = title.match(/^\[([^\]]*)\](?:\s+|$)/);
  if (!options) {
    if (title.startsWith('[')) fail('Malformed listing options');
    return {title, opts: {}};
  }
  const opts = {};
  for (const field of options[1].trim().split(/\s+/).filter(Boolean)) {
    const eq = field.indexOf('=');
    if (eq < 1) fail('Invalid listing option ' + field);
    const key = field.slice(0, eq), value = field.slice(eq + 1);
    if (opts[key] !== undefined) fail('Duplicate listing option ' + key);
    opts[key] = value;
  }
  return {title: title.slice(options[0].length), opts};
}

function excerpt(opts, length) {
  let first = 1, last = length, start = 1;
  if (opts.lines) {
    const m = /^([1-9]\d{0,6})(?:-([1-9]\d{0,6}))?$/.exec(opts.lines);
    if (!m) fail('Invalid listing option lines=' + opts.lines);
    first = Number(m[1]);
    last = Number(m[2] || m[1]);
  }
  if (opts.start) {
    if (!/^[1-9]\d{0,6}$/.test(opts.start)) fail('Expected a single starting line');
    start = Number(opts.start);
  }
  let highlights;
  if (opts.highlight) {
    highlights = opts.highlight.split(',').map(range => {
      const m = /^([1-9]\d{0,7})(?:-([1-9]\d{0,7}))?$/.exec(range);
      if (!m) fail('Invalid highlighted line range');
      return [Number(m[1]), Number(m[2] || m[1])];
    });
  }
  if (last < first || last > length) fail('Listing range outside source');
  const marked = new Set();
  for (const [lo, hi] of highlights || []) {
    if (lo < start + first - 1 || hi > start + last - 1 || hi < lo)
      fail('Highlighted line outside listing excerpt');
    for (let i = lo; i <= hi; ++i) {
      if (marked.has(i)) fail('Overlapping highlighted lines');
      marked.add(i);
    }
  }
  return {first, last, start, marked};
}

function expandTabs(line, tabsize, columns) {
  const size = tabsize;
  let out = '', col = 0;
  for (const ch of line) {
    if (ch === '\t') {
      const next = columns === 'fixed' ? (Math.floor(col / size) + 1) * size : col + size;
      out += ' '.repeat(next - col);
      col = next;
    } else {
      out += ch;
      col++;
    }
  }
  return out;
}

function languageOf(name, extra) {
  if (!name) return null;
  const key = name.toLowerCase();
  const base = languages[key];
  if (!base && !extra) fail('Unknown listing language ' + name);
  const words = new Set(((base?.keywords || '') + ' ' + (extra || '')).trim().split(/\s+/).filter(Boolean));
  return {keywords: words, comment: base?.comment || '//', block: base?.block || null};
}

function highlightLine(line, lang, emph) {
  // Keep the source letters. Package nodes cannot carry inline faces, and math
  // highlighting leaks TeX into extracted text.
  if (!lang && !emph.size) return {text: line, marked: false};
  let marked = false, i = 0;
  while (i < line.length) {
    if (lang?.comment && line.startsWith(lang.comment, i)) {
      marked = true;
      break;
    }
    if (/[A-Za-z_]/.test(line[i])) {
      let j = i + 1;
      while (j < line.length && /[A-Za-z0-9_]/.test(line[j])) j++;
      const word = line.slice(i, j);
      if (emph.has(word) || lang?.keywords.has(word)) marked = true;
      i = j;
      continue;
    }
    i++;
  }
  return {text: line || ' ', marked};
}

function frameRule(width, kind) {
  if (kind === 'ruled') return '-'.repeat(width);
  return '+' + '-'.repeat(Math.max(2, width - 2)) + '+';
}

function frameLine(text, width, kind) {
  if (kind === 'ruled') return text;
  const inner = Math.max(0, width - 4);
  const body = text.length > inner ? text.slice(0, inner) : text + ' '.repeat(inner - text.length);
  return '| ' + body + ' |';
}

function renderListing({anchor, title, body, reference, locale, opts}, n) {
  if (!body.trim()) fail('Expected source lines');
  const lines = body.replace(/\n$/, '').split('\n');
  const selection = excerpt(opts, lines.length);
  const styleName = opts.style || 'plain';
  const style = styles[styleName];
  if (!style) fail('Unknown listing style ' + styleName);
  const numbers = opts.numbers === 'none' ? false : style.numbers;
  const tabsize = opts.tabsize ? Number(opts.tabsize) : 4;
  if (opts.tabsize && (!/^[1-9]$/.test(opts.tabsize) || tabsize > 8)) fail('Expected tabsize from 1 to 8');
  const columns = opts.columns || 'flexible';
  if (columns !== 'fixed' && columns !== 'flexible') fail('Expected columns=fixed or columns=flexible');
  const lang = languageOf(opts.language, opts.keywords);
  const emph = new Set((opts.emph || '').split(',').filter(Boolean));
  for (const word of emph) if (!/^[A-Za-z_][A-Za-z0-9_]*$/.test(word)) fail('Invalid emphasised identifier');
  const escape = opts.escape || '';
  if (escape && (escape.length > 2 || /[\s]/.test(escape))) fail('Expected a short escape delimiter');
  const multi = opts.multicols ? Number(opts.multicols) : style.columns;
  if (opts.multicols && (!/^[2-4]$/.test(opts.multicols))) fail('Expected multicols from 2 to 4');
  const {first, last, start} = selection;
  const width = String(start + last - 1).length;
  const caption = opts.caption ? opts.caption.replaceAll('_', ' ') : title;
  if (opts.caption && (!caption || /[\[\]|#]/.test(caption))) fail('Invalid listing caption');
  collected.push({reference, title: caption, anchor});
  const frame = opts.frame === 'none' ? false : (opts.frame || style.frame);
  const out = [n.heading(heading(locale, reference, caption))];
  const rows = [];
  const pending = [];
  for (let i = first - 1; i < last; ++i) {
    const number = start + i;
    let expanded = expandTabs(lines[i], tabsize, columns);
    if (opts.index !== 'false' && opts.index !== 'no') {
      for (const word of expanded.match(/[A-Za-z_][A-Za-z0-9_]*/g) || []) {
        if (!indexWords.has(word)) indexWords.set(word, []);
        indexWords.get(word).push(reference + ':' + number);
      }
    }
    let escaped = null;
    if (escape) {
      const a = expanded.indexOf(escape);
      const b = a < 0 ? -1 : expanded.indexOf(escape, a + escape.length);
      if (a >= 0 && b < 0) fail('Unclosed listing escape');
      if (a >= 0) {
        escaped = expanded.slice(a + escape.length, b).trim();
        expanded = (expanded.slice(0, a) + expanded.slice(b + escape.length)).trim();
      }
    }
    const source = escaped && !expanded ? escaped : expanded;
    const shown = highlightLine(source, escaped ? null : lang, emph);
    const prefix = numbers ? String(number).padStart(width) + '  ' : '';
    pending.push({number, prefix, text: prefix + shown.text, marked: shown.marked || selection.marked?.has(number), escaped: Boolean(escaped)});
  }
  const inner = Math.max(8, ...pending.map(item => item.text.length));
  const ruleWidth = frame === true ? inner + 4 : inner;
  if (frame) out.push(n.code(frameRule(ruleWidth, frame === true ? 'boxed' : frame)));
  for (const item of pending) {
    const text = frame === true ? frameLine(item.text, ruleWidth, 'boxed') : item.text;
    const row = n.code(text);
    if (item.marked) row.highlight = true;
    if (anchor) {
      const id = anchor + ':' + item.number;
      if (id.length > 96) fail('Listing anchor too long for line references');
      row.id = id;
      row.reference = locale === 'zh-CN' ? '第' + item.number + '行' : 'line ' + item.number;
    }
    rows.push(row);
  }
  if (multi > 1) {
    if (pending.some(item => item.text.includes('|'))) fail('Multicolumn listings cannot contain |');
    const cols = multi;
    for (let i = 0; i < pending.length; i += cols) {
      const cells = [];
      for (let c = 0; c < cols; c++) cells.push(pending[i + c]?.text || ' ');
      out.push(n.row(cells, i === 0, i === 0 ? Array(cols).fill('*').join(',') : ''));
    }
  } else {
    out.push(...rows);
  }
  if (frame) out.push(n.code(frameRule(ruleWidth, frame === true ? 'boxed' : frame)));
  return out;
}

function readListingFile(path) {
  if (!/^[A-Za-z0-9._/-]+$/.test(path) || path.startsWith('/') || path.includes('..') || path.includes(':'))
    fail('Expected a relative listing path');
  const reader = globalThis.typisetRead;
  if (typeof reader !== 'function')
    fail('Listing file input requires a manuscript file reader');
  const text = reader(path);
  if (typeof text !== 'string' || !text.trim()) fail('Empty listing file');
  if (text.length > 1024 * 1024) fail('Listing file exceeds 1 MiB');
  return text.replaceAll('\r\n', '\n').replaceAll('\r', '\n');
}

const code = {
  label: 'Listing', counter: 'listing', document: true,
  parse(input, n) {
    const parsed = parseOptions(input.title);
    let body = input.form === 'line' ? parsed.title : input.body;
    let title = input.form === 'line' ? '' : parsed.title;
    if (parsed.opts.input) body = readListingFile(parsed.opts.input);
    if (input.form === 'line' && !parsed.opts.input) {
      if (!input.title.trim()) fail('Expected inline code');
      return [n.emphasis(input.title.trim())];
    }
    return renderListing({...input, title, body, opts: parsed.opts}, n);
  }
};

const input = {
  label: 'Listing', counter: 'listing',
  parse(input, n) {
    const parsed = parseOptions(input.title);
    const path = (input.body.trim() || parsed.title).trim();
    return renderListing({...input, title: parsed.title === path ? '' : parsed.title, body: readListingFile(path), opts: parsed.opts}, n);
  }
};

const language = {
  parse({title}, n) {
    const m = /^([A-Za-z][A-Za-z0-9+]{0,31})\s+keywords=(.+)$/.exec(title.trim());
    if (!m) fail('Expected language name and keywords=');
    const words = m[2].split(',').map(s => s.trim());
    if (!words.length || words.some(w => !/^[A-Za-z_][A-Za-z0-9_]*$/.test(w)))
      fail('Invalid custom keywords');
    languages[m[1].toLowerCase()] = {keywords: words.join(' '), comment: '//', block: ['/*','*/']};
    return [n.code(m[1] + ' keywords')];
  }
};

const lstindex = {
  parse({locale}, n) {
    if (!indexWords.size) fail('No indexed listing identifiers');
    const title = locale === 'zh-CN' ? '代码索引' : 'Listing Index';
    const out = [n.heading(title)];
    for (const word of [...indexWords.keys()].sort())
      out.push(n.text(word + ': ' + indexWords.get(word).join(', ')));
    return out;
  }
};

const listoflistings = {
  parse({locale}, n) {
    if (!collected.length) fail('No listings to list');
    const title = locale === 'zh-CN' ? '代码目录' : 'List of Listings';
    return [n.heading(title), ...collected.map(item => n.text(item.reference + (item.title ? '. ' + item.title : '')))];
  }
};

const inline = {
  parse({title}, n) {
    const text = title.trim();
    if (!text || text.length > 200) fail('Expected inline code');
    return [n.emphasis(text)];
  }
};

export default {code, input, language, lstindex, listoflistings, inline};
