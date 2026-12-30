import {heading, stepReference, t} from './i18n.mjs';

const catalog = [];
const state = {
  layout: 'plain',
  language: 'english',
  keywords: false,
  custom: new Set()
};

const languages = {
  english: {
   ifs: ['if', 'else', 'elseif', 'switch', 'case', 'otherwise'],
    loops: ['for', 'while', 'repeat', 'foreach', 'until'],
    ends: ['end', 'endif', 'endfor', 'endwhile', 'endswitch', 'until']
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

function styleCode(code) {
  if (!state.keywords) return {text: code, emphasis: false};
  const token = code.split(/\s+/, 1)[0].replace(/:$/, '').toLowerCase();
  const {keys} = words();
  if (!keys.has(token)) return {text: code, emphasis: false};
  const rest = code.slice(code.split(/\s+/, 1)[0].length);
  return {text: token + rest, emphasis: true};
}

function frame(kind) {
  if (kind === 'ruled') {
    return [
      {draw: true, items: [['line', 0, 8, 400, 8], ['line', 0, 16, 400, 16]], height: 24},
      {draw: true, items: [['line', 0, 8, 400, 8]], height: 16, after: true}
    ];
  }
  if (kind === 'boxed') {
    return [
      {draw: true, items: [['box', 0, 0, 400, 20], ['text', 200, 10, 380, 'boxed']], height: 20},
      {draw: true, items: [['box', 0, 0, 400, 12]], height: 12, after: true}
    ];
  }
  return [];
}

function parseAlgorithm({title, body, reference, locale, anchor}, n, kindLabel) {
  const out = [n.heading(heading(locale, reference, title))];
  catalog.push(reference + (title ? '. ' + title : ''));
  const layout = /^(boxed|ruled|plain)\b/.exec(title || '');
  const kind = layout ? layout[1] : state.layout;
  for (const piece of frame(kind)) {
    if (!piece.after) out.push(n.drawing(400, piece.height, piece.items));
  }
  let step = 0, depth = -1;
  const source = body.split('\n');
  for (const [i, line] of source.entries()) {
    if (!line.trim()) continue;
    const directive = /^(layout|language|keywords):\s*(.+)$/i.exec(line.trim());
    if (directive && !/^\s/.test(line)) {
      const key = directive[1].toLowerCase(), value = directive[2].trim().toLowerCase();
      if (key === 'layout' && ['boxed', 'ruled', 'plain'].includes(value)) state.layout = value;
      else if (key === 'language' && languages[value]) state.language = value;
      else if (key === 'keywords' && ['on', 'off'].includes(value)) state.keywords = value === 'on';
      else throw Error('Unknown algorithm setting at body line ' + (i + 1));
      continue;
    }
    const field = /^(in|out|input|output):\s*(.+)$/i.exec(line);
    if (field) {
      out.push(n.text(t(locale, /^in/i.test(field[1]) ? 'Input' : 'Output') + field[2]));
      continue;
    }
    const named = /^(procedure|function)\s+([A-Za-z][\w]{0,47})\((.*)\)\s*$/i.exec(line.trim());
    if (named) {
      if (/^\s/.test(line)) throw Error('Write a procedure or function at the outer level');
      const namedKind = named[1][0].toUpperCase() + named[1].slice(1).toLowerCase();
      out.push(n.emphasis(namedKind + ' ' + named[2] + '(' + named[3].trim() + ')'));
      depth = 0;
      continue;
    }
    const [, space, code] = /^( *)(?:- )?(.+)$/.exec(line);
    const d = space.length / 2;
    if (!Number.isInteger(d) || d > depth + 1 || d > 7 || code.includes('\t'))
      throw Error('Use two spaces per nesting level at body line ' + (i + 1));
    if (code.startsWith('//')) {
      out.push(n.emphasis(code, d + 1));
      continue;
    }
    depth = d;
    const tag = /^#([\w:.-]{1,96}) +(\S.*)$/.exec(code);
    if (code.startsWith('#') && (!tag || tag[2].startsWith('//')))
      throw Error('Expected #id followed by a step at body line ' + (i + 1));
    const raw = tag ? tag[2] : code;
    const styled = styleCode(raw);
    const math = /\$[^$\n]+\$/.test(styled.text);
    const row = styled.emphasis || math
      ? n.emphasis((step + 1) + '.  ' + styled.text, d + 1)
      : n.step(++step + '.  ' + styled.text, d + 1);
    if (styled.emphasis || math) step++;
    out.push(tag ? {...row, id: tag[1], reference: stepReference(locale, reference, step)} : row);
  }
  if (!step) throw Error('Expected at least one step');
  for (const piece of frame(kind)) {
    if (piece.after) out.push(n.drawing(400, piece.height, piece.items));
  }
  if (kindLabel) out[0] = n.heading(heading(locale, reference, title));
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
      for (const item of catalog) out.push(n.text(item));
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
        return [{type: 'text', text: 'Keyword language: ' + state.language, indent: 0}];
      }
      const custom = /^custom\s+([A-Za-z][A-Za-z0-9 ,_-]{0,80})$/.exec(spec);
      if (!custom) throw Error('Expected english, french, german, or custom words');
      for (const word of custom[1].split(/[,\s]+/).filter(Boolean)) state.custom.add(word.toLowerCase());
      state.keywords = true;
      return [{type: 'text', text: 'Custom keywords: ' + custom[1], indent: 0}];
    }
  },
  algorithmstyle: {
    label: 'Algorithm style', counter: false,
    parse({title, body}) {
      const value = (title || body).trim().toLowerCase();
      if (!['boxed', 'ruled', 'plain'].includes(value)) throw Error('Expected boxed, ruled or plain');
      state.layout = value;
      if (value !== 'plain') state.keywords = true;
      return [{type: 'text', text: 'Algorithm layout: ' + value, indent: 0}];
    }
  }
};
