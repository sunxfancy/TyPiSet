import {heading, stepReference, t} from './i18n.mjs';

const catalog = [];
const state = {
  layout: 'plain',
  language: 'english',
  keywords: true,
  custom: new Set()
};

const languages = {
  english: {
    ifs: ['if', 'else', 'elseif', 'switch', 'case', 'otherwise'],
    loops: ['for', 'while', 'repeat', 'foreach', 'until'],
    ends: ['end', 'endif', 'endfor', 'endwhile', 'endswitch', 'until', 'endfunction', 'endprocedure']
  },
  french: {
    ifs: ['si', 'sinon', 'sinonsi', 'selon', 'cas', 'autre'],
    loops: ['pour', 'tantque', 'repeter', 'pourchaque', 'jusqua'],
    ends: ['fin', 'finsi', 'finpour', 'fintantque', 'finselon', 'jusqua']
  },
  german: {
    ifs: ['wenn', 'sonst', 'sonstwenn', 'wahl', 'fall', 'sonstfall'],
    loops: ['fuer', 'solange', 'wiederhole', 'fuerjedes', 'bis'],
    ends: ['ende', 'endewenn', 'endefuer', 'endesolange', 'endewahl', 'bis']
  }
};

function words() {
  const pack = languages[state.language] || languages.english;
  return {
    keys: new Set([...pack.ifs, ...pack.loops, ...pack.ends, ...state.custom]),
    ends: new Set(pack.ends)
  };
}

function splitComment(code) {
  const slash = code.search(/\s*\/\/(?:\s|$)/);
  if (slash >= 0) return {code: code.slice(0, slash).trim(), comment: code.slice(slash).replace(/^\s*\/\/\s*/, '').trim()};
  const block = /\/\*\s*([\s\S]*?)\s*\*\//.exec(code);
  if (block) return {code: (code.slice(0, block.index) + code.slice(block.index + block[0].length)).trim(), comment: block[1].trim()};
  if (code.startsWith('//')) return {code: '', comment: code.replace(/^\/\/\s*/, '')};
  return {code, comment: ''};
}

function styleCode(code) {
  if (!state.keywords) return code;
  const {keys} = words();
  return code.replace(/\b([A-Za-z][A-Za-z0-9]*)\b/g, token => {
    return keys.has(token.toLowerCase()) ? '$\\mathbf{' + token + '}$' : token;
  });
}

function remarkLine(comment, indent, n) {
  return n.emphasis('Remark. ' + comment.trim(), indent);
}

function frame(kind) {
  if (kind === 'ruled') {
    return [
      {draw: true, items: [['line', 0, 8, 400, 8], ['line', 0, 16, 400, 16]], height: 24},
      {draw: true, items: [['line', 0, 8, 400, 8]], height: 16, after: true}
    ];
  }
  return [];
}

function boxedRail(n, kind, height = 14) {
  const left = 6, right = 394;
  const items = [['line', left, 0, left, height], ['line', right, 0, right, height]];
  if (kind === 'top') items.unshift(['line', left, 0, right, 0], ['line', left, 2, right, 2]);
  if (kind === 'bottom') items.push(['line', left, height, right, height], ['line', left, height - 2, right, height - 2]);
  return n.drawing(400, height, items);
}

function parseAlgorithm({title, body, reference, locale, anchor}, n, kindLabel) {
  const layout = /^(boxed|ruled|plain)\b/.exec(title || '');
  const headingTitle = layout ? title.slice(layout[0].length).trim() : title;
  const out = [n.heading(heading(locale, reference, headingTitle))];
  catalog.push(reference + (headingTitle ? '. ' + headingTitle : ''));
  const kind = layout ? layout[1] : state.layout;
  const boxed = kind === 'boxed';
  let boxedOpen = false;
  function openBox() {
    if (!boxed || boxedOpen) return;
    out.push(boxedRail(n, 'top'));
    boxedOpen = true;
  }
  for (const piece of frame(kind)) {
    if (!piece.after) out.push(n.drawing(400, piece.height, piece.items));
  }
  let step = 0, depth = -1, boxLines = 0, inSwitch = false;
  const switchStart = new Set(['switch', 'selon', 'wahl']);
  const switchBranch = new Set(['case', 'otherwise', 'cas', 'autre', 'fall', 'sonstfall']);
  const switchEnd = new Set(['endswitch', 'finselon', 'endewahl']);
  function boxPush(node) {
    if (boxed && boxLines++) out.push(boxedRail(n, 'middle', 20));
    out.push(node);
  }
  function stepKeyword(raw) {
    const head = /^([A-Za-z][A-Za-z0-9]*)/.exec(raw.trim());
    return head ? head[1].toLowerCase() : '';
  }
  let inlineComments = false;
  const source = body.split('\n');
  for (const [i, line] of source.entries()) {
    if (!line.trim()) continue;
    const directive = /^(layout|language|keywords|comments):\s*(.+)$/i.exec(line.trim());
    if (directive && !/^\s/.test(line)) {
      const key = directive[1].toLowerCase(), value = directive[2].trim().toLowerCase();
      if (key === 'layout' && ['boxed', 'ruled', 'plain'].includes(value)) state.layout = value;
      else if (key === 'language' && languages[value]) state.language = value;
      else if (key === 'keywords' && ['on', 'off'].includes(value)) state.keywords = value === 'on';
      else if (key === 'comments' && ['inline', 'separate'].includes(value)) inlineComments = value === 'inline';
      else throw Error('Unknown algorithm setting at body line ' + (i + 1));
      continue;
    }
    const field = /^(in|out|input|output):\s*(.+)$/i.exec(line);
    if (field) {
      openBox();
      boxPush(n.text(t(locale, /^in/i.test(field[1]) ? 'Input' : 'Output') + field[2]));
      continue;
    }
    const named = /^(procedure|function)\s+([A-Za-z][\w]{0,47})\((.*)\)\s*$/i.exec(line.trim());
    if (named) {
      if (/^\s/.test(line)) throw Error('Write a procedure or function at the outer level');
      openBox();
      const namedKind = named[1][0].toUpperCase() + named[1].slice(1).toLowerCase();
      boxPush(n.emphasis(namedKind + ' ' + named[2] + '(' + named[3].trim() + ')'));
      depth = 0;
      continue;
    }
    const [, space, rawLine] = /^( *)(?:- )?(.+)$/.exec(line);
    const d = space.length / 2;
    if (!Number.isInteger(d) || d > depth + 1 || d > 7 || rawLine.includes('\t'))
      throw Error('Use two spaces per nesting level at body line ' + (i + 1));
    const split = inlineComments ? {code: rawLine, comment: ''} : splitComment(rawLine);
    if (!split.code && split.comment) {
      openBox();
      boxPush(n.emphasis('Remark. ' + split.comment, d + 1));
      continue;
    }
    depth = d;
    const tag = /^#([\w:.-]{1,96}) +(\S.*)$/.exec(split.code);
    if (split.code.startsWith('#') && (!tag || tag[2].startsWith('//')))
      throw Error('Expected #id followed by a step at body line ' + (i + 1));
    const raw = tag ? tag[2] : split.code;
    const styled = styleCode(raw);
    const remark = split.comment;
    const kw = stepKeyword(raw);
    openBox();
    if (switchStart.has(kw)) {
      inSwitch = true;
      boxPush(n.emphasis(styled, d + 1));
      if (remark) boxPush(remarkLine(remark, d + 2, n));
      continue;
    }
    if (inSwitch && switchBranch.has(kw)) {
      boxPush(n.emphasis(styled, d + 2));
      if (remark) boxPush(remarkLine(remark, d + 3, n));
      continue;
    }
    if (switchEnd.has(kw)) {
      inSwitch = false;
      boxPush(n.text(styled, d + 1));
      if (remark) boxPush(remarkLine(remark, d + 2, n));
      continue;
    }
    step++;
    const row = n.step(step + '.  ' + styled, d + 1);
    boxPush(tag ? {...row, id: tag[1], reference: stepReference(locale, reference, step)} : row);
    if (remark) boxPush(remarkLine(remark, d + 2, n));
  }
  if (!step) throw Error('Expected at least one step');
  if (boxed) out.push(boxedRail(n, 'bottom'));
  for (const piece of frame(kind)) {
    if (piece.after) out.push(n.drawing(400, piece.height, piece.items));
  }
  if (kindLabel) out[0] = n.heading(heading(locale, reference, headingTitle));
  if (anchor) catalog[catalog.length - 1] += '';
  return out;
}

function standalone(kind) {
  return {
    label: kind, counter: kind.toLowerCase(), document: true,
    parse(input, n) {
      const named = /^([A-Za-z][\w]{0,47})\((.*)\)\s*$/.exec(input.title.trim());
      if (!named) throw Error('Expected ' + kind.toLowerCase() + ' name and arguments');
      const body = kind + ' ' + named[1] + '(' + named[2] + ')\n' + input.body;
      return parseAlgorithm({...input, title: named[1], body}, n, kind);
    }
  };
}

export default {
  algorithm: {
    label: 'Algorithm', counter: 'algorithm', document: true,
    parse(input, n) {
      return parseAlgorithm(input, n);
    }
  },
  procedure: standalone('Procedure'),
  function: standalone('Function'),
  listofalgorithms: {
    label: 'List of algorithms', counter: false, document: true,
    parse({title, reference, locale}, n) {
      const out = [n.heading(heading(locale, reference || 'List of algorithms', title))];
      if (!catalog.length) out.push(n.text('No algorithms yet.'));
      for (const [index, item] of catalog.entries())
        out.push(n.text((index + 1) + '.  ' + item));
      return out;
    }
  },
  keywordset: {
    label: 'Keywords', counter: false,
    parse({title, body}) {
      const spec = (title || body).trim();
      const lang = /^(english|french|german)$/i.exec(spec);
      if (lang) {
        state.language = lang[1].toLowerCase();
        state.keywords = true;
        return [{type: 'text', text: '\u200b', indent: 0}];
      }
      const custom = /^custom\s+([A-Za-z][A-Za-z0-9 ,_-]{0,80})$/.exec(spec);
      if (!custom) throw Error('Expected english, french, german, or custom words');
      for (const word of custom[1].split(/[,\s]+/).filter(Boolean)) state.custom.add(word.toLowerCase());
      state.keywords = true;
      return [{type: 'text', text: '\u200b', indent: 0}];
    }
  },
  algorithmstyle: {
    label: 'Algorithm style', counter: false,
    parse({title, body}) {
      const value = (title || body).trim().toLowerCase();
      if (!['boxed', 'ruled', 'plain'].includes(value)) throw Error('Expected boxed, ruled or plain');
      state.layout = value;
      if (value !== 'plain') state.keywords = true;
      return [{type: 'text', text: '\u200b', indent: 0}];
    }
  }
};