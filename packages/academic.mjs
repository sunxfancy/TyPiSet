import {academicHeading} from './i18n.mjs';

// Shared academic counters are local to the package.
// A display can follow a paragraph immediately. Keep the ending mark
// inside the last node, including when the proof ends with a display.
const styles = {
  current: 'plain',
  custom: new Map(),
  names: new Map()
};

function splitDisplays(text) {
  const parts = [];
  const pattern = /\\\[([\s\S]+?)\\\]|\$\$([\s\S]+?)\$\$/g;
  let at = 0;
  for (const match of text.matchAll(pattern)) {
    const before = text.slice(at, match.index).trim();
    if (before) parts.push({kind:'prose', text:before});
    const tex = (match[1] || match[2] || '').trim();
    if (!tex) throw Error('Empty display equation');
    parts.push({kind:'equation', text:tex.replace(/\s+/g, ' ')});
    at = match.index + match[0].length;
  }
  const rest = text.slice(at).trim();
  if (rest) parts.push({kind:'prose', text:rest});
  return parts;
}

function paragraphs(body, style) {
  const parts = [];
  let prose = [], equation = [], closing = '', align = null;
  function flush() {
    if (prose.length) {
      for (const piece of splitDisplays(prose.join(' ')))
        parts.push(piece.kind === 'prose' ? {kind:style, text:piece.text} : piece);
    }
    prose = [];
  }
  function flushAlign() {
    if (!align) return;
    if (!align.rows.length) throw Error('Expected one equation per line');
    parts.push({kind:'align', rows:align.rows, anchor:align.anchor});
    align = null;
  }
  for (const line of body.split('\n')) {
    let text = line.trim();
    const indent = line.length - line.trimStart().length;
    if (align) {
      if (!text) {
        flushAlign();
        continue;
      }
      // A dedent closes an indented alignment even without a blank line.
      // Preserve legacy flat blocks and indented rows starting with minus.
      if ((align.indented && indent <= align.indent) || text.startsWith('@') || text.startsWith('$$') || text.startsWith('\\[')) {
        flushAlign();
      } else {
        if (!align.rows.length) align.indented = indent > align.indent;
        align.rows.push(text);
        continue;
      }
    }
    if (!closing && text.startsWith('@align')) {
      flush();
      const spec = text.slice(6).trim();
      const named = /^#([\w:.-]{1,96})(?:\s+(.*))?$/.exec(spec);
      align = {anchor: named ? named[1] : '', rows: [], indent, indented:false};
      continue;
    }
    if (!closing && (text.startsWith('$$') || text.startsWith('\\['))) {
      flush();
      closing = text.startsWith('$$') ? '$$' : '\\]';
      text = text.slice(2).trim();
    }
    if (closing) {
      const end = text.endsWith(closing);
      if (end) text = text.slice(0,-2).trim();
      if (text) equation.push(text);
      if (end) {
        if (!equation.length) throw Error('Empty display equation');
        parts.push({kind:'equation', text:equation.join(' ')});
        equation = [];
        closing = '';
      }
    } else if (text) {
      if (/^(?:[-+*]|\d+[.)])\s+/.test(text)) flush();
      prose.push(text);
    }
    else flush();
  }
  if (closing) throw Error('Expected closing ' + closing);
  flushAlign();
  flush();
  return parts;
}

function noteTitle(title) {
  const text = title.trim();
  const m = /^\[([^\]]{1,80})\]$/.exec(text);
  return m ? m[1] : text;
}

function headingFor(locale, reference, title, proof, styleName) {
  const note = noteTitle(title);
  if (proof && /^!\s*\S/.test(title.trim())) return title.trim().slice(1).trim().replace(/\.$/, '') + '.';
  if (styleName === 'remark' && !proof) {
    const head = academicHeading(locale, reference, note, false).replace(/\.$/, '');
    return head + '.';
  }
  return academicHeading(locale, reference, note, proof);
}

function bodyStyle(config, fallback) {
  const chosen = styles.custom.get(styles.current);
  if (chosen) return chosen.body;
  if (styles.current === 'definition' || styles.current === 'remark') return 'text';
  if (fallback === 'text') return 'text';
  if (styles.current === 'plain') return fallback;
  return config.style;
}

function parse({title,body,reference,config,locale,equationStart}, node, proof=false) {
  body = body.replace(/\t/g, ' ');
  if (!body.trim()) throw Error('Expected an indented body');
  let qed = 'auto';
  const lines = body.split('\n');
  if (/^qed:\s*(auto|here|last|display|none)\s*$/i.test(lines[0] || '')) {
    qed = lines.shift().split(':')[1].trim().toLowerCase();
    body = lines.join('\n');
  }
  const styleName = proof ? 'plain' : styles.current;
  const custom = styles.custom.get(styleName);
  let head = headingFor(locale, reference, title, proof, styleName);
  if (custom?.punct) head = head.replace(/\.$/, custom.punct);
  const parts = paragraphs(body, bodyStyle(config, config.style));
  if (proof && qed !== 'none') {
    const mark = qed === 'display' || qed === 'auto';
    const last = parts.at(-1);
    if (qed === 'here' && last.kind !== 'align') {
      last.text += last.kind === 'equation' ? '\\qquad\\square' : ' $\\square$';
    } else if (last.kind === 'equation' && mark) {
      if (!/\\(?:square|Box|blacksquare)(?:\s*\\label\{[^}]+\})?$/.test(last.text))
        last.text += '\\quad\\square';
    } else if (qed === 'display' && last.kind !== 'equation') {
      parts.push({kind:'equation', text:'\\square'});
    } else if (qed === 'last') {
      last.text += last.kind === 'equation' ? '\\quad\\square' : ' $\\square$';
    } else if (last.kind !== 'align' && !/\\(?:square|Box|blacksquare)\s*(?:\$|\\\))$/.test(last.text || '')) {
      last.text += ' $\\square$';
    }
  }
  const headingNode = (styleName === 'remark' || custom?.head === 'emphasis')
    ? node.emphasis(head)
    : node.heading(head);
  if (styleName === 'remark') headingNode.styleHint = 'remark';
  let next = equationStart || 1;
  const bodyNodes = [];
  for (const part of parts) {
    if (part.kind !== 'align') {
      bodyNodes.push(node[part.kind](part.text));
      continue;
    }
    for (const raw of part.rows) {
      let tex = raw, id = '';
      if (tex.startsWith('#')) {
        const named = /^#([\w:.-]{1,96})\s+(.+)$/.exec(tex);
        if (!named) throw Error('Expected #id followed by an equation');
        id = named[1];
        tex = named[2];
      }
      const suppress = /\\(?:notag|nonumber)\b/.test(tex);
      tex = tex.replace(/\\(?:notag|nonumber)\b/g, ' ').replace(/\\tag\*?\{[^{}]*\}/g, ' ').replace(/\$/g, '').replace(/\s+/g, ' ').trim();
      let split;
      try {
        split = typiset.math.splitAligned(tex);
      } catch (error) {
        if (!/relation|alignment point|both sides/.test(String(error.message || error))) throw error;
        split = {left: '', right: tex, numbered: true, label: ''};
      }
      if (split.label && id) throw Error("Use only one row label");
      id = split.label || id;
      const number = suppress ? 0 : next++;
      bodyNodes.push(node.aligned(split.left, split.right, {
        id: suppress ? '' : id,
        number,
        reference: number ? 'Equation ' + number : ''
      }));
    }
  }
  return [headingNode, ...bodyNodes];
}

function named(kind, spec) {
  const inner = spec.parse;
  return {...spec, parse(input, node) {
    const alias = styles.names.get(kind);
    if (!alias) return inner(input, node);
    const numbered = input.number ? alias + ' ' + input.number : alias;
    return inner({...input, reference: numbered, config: {...input.config, label: alias}}, node);
  }};
}
const make=(kind,label,counter,style='text')=>named(kind,{label,counter,style,scope:'section',parse});
function star(kind, label, style) {
  return named(kind, {label, counter:false, style, scope:'section', parse});
}

function applyName(kind, name) {
  if (name) styles.names.set(kind, name);
}

export default {
  theorem:make('theorem','Theorem','theorem','emphasis'),
  lemma:make('lemma','Lemma','theorem','emphasis'),
  corollary:make('corollary','Corollary','theorem','emphasis'),
  proposition:make('proposition','Proposition','theorem','emphasis'),
  assumption:make('assumption','Assumption','assumption'),
  definition:make('definition','Definition','definition'),
  example:make('example','Example','example'),
  remark:make('remark','Remark',false),
  question:make('question','Question','question'),
  openproblem:make('openproblem','Open Problem','openproblem'),
  proof: named('proof', {
    label: 'Proof', counter: false, style: 'text', scope: 'section',
    parse: (input, node) => parse(input, node, true)
  }),
  theoremstar:star('theorem','Theorem','emphasis'),
  lemmastar:star('lemma','Lemma','emphasis'),
  corollarystar:star('corollary','Corollary','emphasis'),
  propositionstar:star('proposition','Proposition','emphasis'),
  definitionstar:star('definition','Definition','text'),
  remarkstar:star('remark','Remark','text'),
  theoremname:{
    label:'Theorem name', counter:false,
    parse({title, body}) {
      const spec = (title || body).trim();
      const m = /^(theorem|lemma|corollary|proposition|definition|example|remark|assumption|proof)\s+(.{1,48})$/i.exec(spec);
      if (!m) throw Error('Expected environment name and heading text');
      applyName(m[1].toLowerCase(), m[2].trim());
      return [{type:'text', text:'\u200b', indent:0}];
    }
  },
  theoremstyle:{
    label:'Theorem style', counter:false,
    parse({title,body}) {
      const spec = (title || body).trim();
      const named = /^(plain|definition|remark)$/i.exec(spec);
      if (named) {
        styles.current = named[1].toLowerCase();
        return [{
          type: 'text',
          text: 'Theorem style ' + styles.current + '.',
          indent: 0
        }];
      }
      const custom = /^([A-Za-z][A-Za-z0-9-]{0,31})(?:\s+body=(text|emphasis))?(?:\s+head=(heading|emphasis))?(?:\s+punct=(\S{1,3}))?$/.exec(spec);
      if (!custom || !custom[2]) throw Error('Expected plain, definition, remark, or Name body=text|emphasis');
      styles.current = custom[1];
      styles.custom.set(custom[1], {
        name: custom[1],
        body: custom[2],
        head: custom[3] || 'heading',
        punct: custom[4] || '.'
      });
      const head = custom[3] || 'heading';
      return [{
        type: 'text',
        text: 'Custom theorem style ' + custom[1] + ' (body=' + custom[2] + ', head=' + head + ').',
        indent: 0
      }];
    }
  }
};
