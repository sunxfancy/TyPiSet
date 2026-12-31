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
  boxed: {numbers: true, frame: 'single', columns: 1},
  ruled: {numbers: true, frame: 'lines', columns: 1},
  plainnumbers: {numbers: false, frame: false, columns: 1},
  boldkeywords: {numbers: true, frame: false, columns: 1, keywordFace: 'bold'}
};

const stopWords = new Set(['a','an','the','and','or','of','to','in','on','for','is','it','as','at','by','from','with','this','that','these','those','be','are','was','were','been','not','but','if','then','else']);

const collected = [];
const indexWords = new Map();
const globals = {};

function fail(message) { throw Error(message); }

function parseOptions(title) {
  const options = title.match(/^\[([^\]]*)\](?:\s+|$)/);
  if (!options) {
    if (title.startsWith('[')) fail('Malformed listing options');
    return {title, opts: {}};
  }
  const opts = {};
  const body = options[1].trim();
  const fields = [];
  let current = '', depth = 0;
  for (const ch of body) {
    if (ch === '{' ) depth++;
    if (ch === '}') depth = Math.max(0, depth - 1);
    if (/\s/.test(ch) && depth === 0) {
      if (current) fields.push(current);
      current = '';
    } else current += ch;
  }
  if (current) fields.push(current);
  for (const field of fields) {
    const eq = field.indexOf('=');
    if (eq < 1) fail('Invalid listing option ' + field);
    const key = field.slice(0, eq), value = field.slice(eq + 1).replace(/^\{|\}$/g, '');
    if (opts[key] !== undefined) fail('Duplicate listing option ' + key);
    opts[key] = value;
  }
  return {title: title.slice(options[0].length), opts};
}

function merged(opts) {
  return {...globals, ...opts};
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
  } else if (opts.firstnumber && /^[1-9]\d{0,6}$/.test(opts.firstnumber)) {
    start = Number(opts.firstnumber);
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
      out += ' '.repeat(Math.max(1, next - col));
      col = next;
    } else {
      out += ch;
      col++;
    }
  }
  return out;
}

function languageOf(name, extra) {
  if (!name) return extra ? {keywords: new Set(extra.trim().split(/\s+/).filter(Boolean)), comment: '//', block: ['/*','*/'], more: new Set()} : null;
  const key = name.toLowerCase();
  const base = languages[key];
  if (!base && !extra) fail('Unknown listing language ' + name);
  const words = new Set(((base?.keywords || '') + ' ' + (extra || '')).trim().split(/\s+/).filter(Boolean));
  const more = new Set((base?.more || '').trim().split(/\s+/).filter(Boolean));
  return {
    keywords: words,
    more,
    comment: base?.comment || '//',
    block: base?.block || null,
    keywordFace: base?.keywordFace
  };
}

function wrapMark(kind, text) {
  if (!text) return text;
  const open = kind === 'comment' ? 'C' : kind === 'emph' ? 'E' : 'K';
  return '\x7f' + open + text + '\x7f' + open.toLowerCase();
}

function highlightLine(line, lang, emph, showSpaces) {
  if (!line) return {text: lang || emph.size ? ' ' : '', marked: false};
  let out = '', i = 0, marked = false;
  const paint = showSpaces ? line.replaceAll(' ', '·') : line;
  const source = paint;
  while (i < source.length) {
    if (lang?.comment && source.startsWith(lang.comment, i)) {
      out += wrapMark('comment', source.slice(i));
      marked = true;
      break;
    }
    if (/[A-Za-z_]/.test(source[i])) {
      let j = i + 1;
      while (j < source.length && /[A-Za-z0-9_]/.test(source[j])) j++;
      const word = source.slice(i, j);
      if (emph.has(word)) {
        out += wrapMark('emph', word);
        marked = true;
      } else if (lang?.keywords.has(word) || lang?.more?.has(word)) {
        out += lang.keywordFace === 'bold' ? wrapMark('emph', word) : wrapMark('keyword', word);
        marked = true;
      } else out += word;
      i = j;
      continue;
    }
    out += source[i++];
  }
  return {text: out || ' ', marked};
}

function frameKind(value) {
  if (!value || value === 'none' || value === 'false') return false;
  if (value === true || value === 'single' || value === 'shadowbox' || value === 'boxed') return 'single';
  if (value === 'lines' || value === 'ruled' || value === 'topline' || value === 'bottomline' || value === 'leftline')
    return value === 'ruled' ? 'lines' : value;
  fail('Unknown listing frame ' + value);
}

function frameRule(width, kind) {
  if (kind === 'lines' || kind === 'topline' || kind === 'bottomline') return '-'.repeat(width);
  if (kind === 'leftline') return '|';
  return '+' + '-'.repeat(Math.max(2, width - 2)) + '+';
}

function displayWidth(text) {
  let units = 0;
  for (const ch of text) {
    const cp = ch.codePointAt(0);
    units += cp > 0x7f ? 2 : 1;
  }
  return units;
}

function frameLine(text, width, kind) {
  if (kind === 'lines' || kind === 'topline' || kind === 'bottomline') return text;
  if (kind === 'leftline') return '| ' + text;
  const inner = Math.max(0, width - 4);
  const clean = text.replace(/\x7f./g, '');
  const need = displayWidth(clean);
  if (need > inner) return '| ' + text + ' |';
  const body = text + ' '.repeat(inner - need);
  return '| ' + body + ' |';
}

function framedRowBody(item) {
  const core = item.text.replace(/\x7f./g, '').trim();
  if (item.escapeText && !core) return wrapMark('emph', item.escapeText);
  let row = item.text;
  if (item.escapeText) row = wrapMark('emph', item.escapeText) + (core ? ' ' + item.text : '');
  return row;
}

function rowVisible(item) {
  return framedRowBody(item).replace(/\x7f./g, '');
}

function renderListing({anchor, title, body, reference, locale, opts}, n) {
  opts = merged(opts);
  if (!body.trim()) fail('Expected source lines');
  const lines = body.replace(/\n$/, '').split('\n');
  const selection = excerpt(opts, lines.length);
  const styleName = opts.style || 'plain';
  const style = styles[styleName];
  if (!style) fail('Unknown listing style ' + styleName);
  const numbers = opts.numbers === 'none' ? false : (opts.numbers === 'left' || opts.numbers === 'right' || style.numbers);
  const tabsize = opts.tabsize ? Number(opts.tabsize) : 4;
  if (opts.tabsize && (!/^[1-9]$/.test(opts.tabsize) || tabsize > 8)) fail('Expected tabsize from 1 to 8');
    const columns = opts.columns || 'fixed';
  if (!['fixed', 'flexible', 'fullflexible'].includes(columns))
    fail('Expected columns=fixed, flexible or fullflexible');
  const lang = languageOf(opts.language, [opts.keywords, opts.morekeywords, opts.moreemph].filter(Boolean).join(' '));
  if (style.keywordFace) lang.keywordFace = style.keywordFace;
  const emph = new Set((opts.emph || '').split(',').filter(Boolean));
  for (const word of emph) if (!/^[A-Za-z_][A-Za-z0-9_]*$/.test(word)) fail('Invalid emphasised identifier');
  const escape = opts.escape || opts.escapeinside || '';
  const escapeDelim = escape.length === 2 ? escape : escape;
  if (escape && (escapeDelim.length > 2 || /[\s]/.test(escapeDelim))) fail('Expected a short escape delimiter');
  const multi = opts.multicols ? Number(opts.multicols) : style.columns;
  if (opts.multicols && (!/^[2-4]$/.test(opts.multicols))) fail('Expected multicols from 2 to 4');
  const {first, last, start} = selection;
  const width = String(start + last - 1).length;
  const caption = opts.caption ? opts.caption.replaceAll('_', ' ') : title;
  if (opts.caption && (!caption || /[\[\]|#]/.test(caption))) fail('Invalid listing caption');
  collected.push({reference, title: caption, anchor});
  const frame = opts.frame === undefined ? (style.frame || false) : frameKind(opts.frame === 'true' ? 'single' : opts.frame);
  const left = opts.xleftmargin ? Number(String(opts.xleftmargin).replace(/pt$/, '')) : 0;
  if (opts.xleftmargin && (!Number.isFinite(left) || left < 0 || left > 72)) fail('Expected xleftmargin from 0 to 72');
  const showSpaces = opts.showspaces === 'true' || opts.showstringspaces === 'true';
  const flexible = opts.columns === 'flexible' || opts.columns === 'fullflexible';
  const out = [n.heading(heading(locale, reference, caption))];
  const pending = [];
  const escapedRows = [];
  for (let i = first - 1; i < last; ++i) {
    const number = start + i;
    let expanded = expandTabs(lines[i], tabsize, flexible ? 'flexible' : 'fixed');
    if (opts.index !== 'false' && opts.index !== 'no') {
      for (const word of expanded.match(/[A-Za-z_][A-Za-z0-9_]*/g) || []) {
        if (stopWords.has(word.toLowerCase())) continue;
        if (!indexWords.has(word)) indexWords.set(word, []);
        const loc = anchor && multi === 1 ? '[#' + anchor + ':' + number + ']' : reference + ' line ' + number;
        indexWords.get(word).push(loc);
      }
    }
    let escaped = null;
    if (escapeDelim) {
      const a = expanded.indexOf(escapeDelim[0] === escapeDelim[1] || escapeDelim.length === 1 ? escapeDelim : escapeDelim[0]);
      const open = escapeDelim.length === 2 && escapeDelim[0] !== escapeDelim[1] ? escapeDelim[0] : escapeDelim;
      const close = escapeDelim.length === 2 && escapeDelim[0] !== escapeDelim[1] ? escapeDelim[1] : escapeDelim;
      const startAt = expanded.indexOf(open);
      const endAt = startAt < 0 ? -1 : expanded.indexOf(close, startAt + open.length);
      if (startAt >= 0 && endAt < 0) fail('Unclosed listing escape');
      if (startAt >= 0) {
        escaped = expanded.slice(startAt + open.length, endAt).trim();
        expanded = (expanded.slice(0, startAt) + expanded.slice(endAt + close.length)).trim();
      }
    }
    if (escaped && !expanded) {
      escapedRows.push({number, text: escaped});
      pending.push({number, prefix: '', text: '', marked: false, escaped: true, escapeText: escaped});
      continue;
    }
    const shown = highlightLine(expanded, lang, emph, showSpaces);
    const prefix = numbers ? String(number).padStart(width) + '  ' : '';
    const flex = flexible ? '\x7fF' : '';
    const pad = left ? ' '.repeat(Math.max(1, Math.round(left / 6))) : '';
    pending.push({
      number,
      prefix,
      text: flex + pad + prefix + shown.text,
      marked: shown.marked || selection.marked?.has(number),
      escaped: Boolean(escaped),
      escapeText: escaped
    });
  }
  const visible = item => item.text.replace(/\x7f./g, '');
  const inner = Math.max(8, ...pending.map(item => displayWidth(rowVisible(item))));
  const ruleWidth = frame === 'single' ? inner + 4 : inner;
  if (frame && frame !== 'bottomline' && frame !== 'leftline')
    out.push(n.code(frameRule(ruleWidth, frame === true ? 'single' : frame)));
  if (multi > 1) {
    if (pending.some(item => visible(item).includes('|'))) fail('Multicolumn listings cannot contain |');
    const cols = multi;
    const rows = Math.ceil(pending.length / cols);
    for (let r = 0; r < rows; r++) {
      const cells = [];
      for (let c = 0; c < cols; c++) {
        const item = pending[c * rows + r];
        cells.push(item ? (item.escaped && !item.text ? item.escapeText : visible(item) || ' ') : ' ');
      }
      out.push(n.row(cells, r === 0, r === 0 ? Array(cols).fill('*').join(',') : ''));
    }
  } else {
    for (const item of pending) {
      const framed = frame === 'single' || frame === true;
      if (!framed && item.escaped && item.escapeText && !item.text.replace(/\x7f./g, '').trim()) {
        const escaped = n.emphasis(item.escapeText);
        if (anchor) {
          escaped.id = anchor + ':' + item.number;
          escaped.reference = locale === 'zh-CN' ? '第' + item.number + '行' : (reference + ', line ' + item.number);
        }
        escapedRows.push(escaped);
        out.push(escaped);
        continue;
      }
      if (!framed && item.escapeText) out.push(n.emphasis(item.escapeText));
      const body = framed ? framedRowBody(item) : item.text;
      const text = framed ? frameLine(body, ruleWidth, 'single')
        : frame === 'leftline' ? frameLine(item.text, ruleWidth, 'leftline') : item.text;
      const row = n.code(text);
      // Physical input row, independent of excerpt and displayed numbering.
      if (!opts.input) row.bodyLine = item.number - start + 1;
      if (item.marked) row.highlight = true;
      if (anchor) {
        const id = anchor + ':' + item.number;
        if (id.length > 96) fail('Listing anchor too long for line references');
        row.id = id;
        row.reference = locale === 'zh-CN' ? '第' + item.number + '行' : (reference + ', line ' + item.number);
      }
      out.push(row);
    }
  }
  if (frame && frame !== 'topline' && frame !== 'leftline')
    out.push(n.code(frameRule(ruleWidth, frame === true ? 'single' : frame)));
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
      const text = (parsed.title || input.title).trim();
      if (!text) fail('Expected inline code');
      return [n.emphasis(text)];
    }
    return renderListing({...input, title, body, opts: parsed.opts}, n);
  }
};

const input = {
  label: 'Listing', counter: 'listing', document: true,
  parse(input, n) {
    const parsed = parseOptions(input.title);
    const path = (input.body.trim() || parsed.title).trim().split(/\s+/)[0];
    if (!path || /[\s|#]/.test(path)) fail('Expected a relative listing path');
    const rest = parsed.title === path ? '' : parsed.title.trim();
    return renderListing({
      ...input,
      title: rest || path,
      body: readListingFile(path),
      opts: {...parsed.opts, input: path}
    }, n);
  }
};

const language = {
  parse({title}, n) {
    const m = /^([A-Za-z][A-Za-z0-9+]{0,31})\s+(?:keywords|morekeywords)=(.+)$/.exec(title.trim());
    if (!m) fail('Expected language name and keywords=');
    const words = m[2].split(/[,\s]+/).map(s => s.trim()).filter(Boolean);
    if (!words.length || words.some(w => !/^[A-Za-z_][A-Za-z0-9_]*$/.test(w)))
      fail('Invalid custom keywords');
    const key = m[1].toLowerCase();
    const previous = languages[key];
    languages[key] = {
      keywords: [...new Set([...(previous?.keywords || '').split(/\s+/).filter(Boolean), ...words])].join(' '),
      more: words.join(' '),
      comment: previous?.comment || '//',
      block: previous?.block || ['/*','*/'],
      keywordFace: 'bold'
    };
    return [n.code(m[1] + ' keywords ' + words.join(' '))];
  }
};

const lstset = {
  parse({title}, n) {
    const parsed = parseOptions(title.startsWith('[') ? title : '[' + title + ']');
    Object.assign(globals, parsed.opts);
    return [n.text('Listing setup')];
  }
};

const lstindex = {
  parse({locale}, n) {
    if (!indexWords.size) fail('No indexed listing identifiers');
    const title = locale === 'zh-CN' ? '代码索引' : 'Listing Index';
    const out = [n.heading(title)];
    for (const word of [...indexWords.keys()].sort((a, b) => a.localeCompare(b)))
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
  counter: false,
  parse({title}, n) {
    const parsed = parseOptions(title);
    let text = (parsed.title || '').trim();
    const braced = /^\{(.*)\}$/.exec(text);
    if (braced) text = braced[1];
    if (!text) {
      const raw = title.trim();
      const m = /^\[([^\]]*)\]\s*(?:\{(.*)\}|(.*))$/.exec(raw);
      if (m) {
        text = (m[2] || m[3] || '').trim();
        Object.assign(parsed.opts, parseOptions('[' + m[1] + '] x').opts);
      }
    }
    if (!text || text.length > 200) fail('Expected inline code');
    const lang = languageOf(parsed.opts.language, parsed.opts.keywords);
    const emph = new Set((parsed.opts.emph || '').split(',').filter(Boolean));
    const shown = highlightLine(text, lang, emph, false);
    return [n.code((parsed.opts.columns && parsed.opts.columns !== 'fixed' ? '\x7fF' : '') + shown.text)];
  }
};

export function bracketListingLine(line) {
  const match = /^\[language=([A-Za-z][A-Za-z0-9+]{0,31})\]\s+(.+)$/.exec(String(line).trim());
  if (!match) return null;
  const language = languageOf(match[1], '');
  const shown = highlightLine(match[2].trim(), language, new Set(), false);
  return shown.text;
}

export function expandInline(source) {
  return source.replace(
    /\[language=([A-Za-z][A-Za-z0-9+]{0,31})\]\s+([^\[\n]{1,200})/g,
    (full, lang, code) => {
      try {
        const trimmed = code.replace(/\s+$/, '');
        if (!trimmed || /[\[\]]/.test(trimmed)) return full;
        const language = languageOf(lang, '');
        const shown = highlightLine(trimmed, language, new Set(), false);
        return shown.text;
      } catch {
        return full;
      }
    });
}

export default {code, input, language, lstindex, listoflistings, inline, lstset};
