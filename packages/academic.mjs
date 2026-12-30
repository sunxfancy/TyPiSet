import {academicHeading} from './i18n.mjs';

// Shared academic counters are local to the package.
// A display can follow a paragraph immediately. Keep the ending mark
// inside the last node, including when the proof ends with a display.
const styles = {
  current: 'plain',
  custom: new Map()
};

function paragraphs(body, style) {
  const parts = [];
  let prose = [], equation = [], closing = '';
  function flush() {
    if (prose.length) parts.push({kind:style, text:prose.join(' ')});
    prose = [];
  }
  for (const line of body.split('\n')) {
    let text = line.trim();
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
    } else if (text) prose.push(text);
    else flush();
  }
  if (closing) throw Error('Expected closing ' + closing);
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
  if (styles.current === 'plain') return fallback;
  return config.style;
}

function parse({title,body,reference,config,locale}, node, proof=false) {
  if (!body.trim()) throw Error('Expected an indented body');
  let qed = 'auto';
  const lines = body.split('\n');
  if (/^qed:\s*(auto|here|last|display|none)\s*$/i.test(lines[0] || '')) {
    qed = lines.shift().split(':')[1].trim().toLowerCase();
    body = lines.join('\n');
  }
  const styleName = proof ? 'plain' : styles.current;
  const head = headingFor(locale, reference, title, proof, styleName);
  const parts = paragraphs(body, bodyStyle(config, config.style));
  if (proof && qed !== 'none') {
    const mark = qed === 'display' || qed === 'auto';
    const last = parts.at(-1);
    if (qed === 'here') {
      last.text += last.kind === 'equation' ? '\\quad\\square' : ' $\\square$';
    } else if (last.kind === 'equation' && mark) {
      if (!/\\(?:square|Box|blacksquare)(?:\s*\\label\{[^}]+\})?$/.test(last.text))
        last.text += '\\quad\\square';
    } else if (qed === 'display' && last.kind !== 'equation') {
      parts.push({kind:'equation', text:'\\square'});
    } else if (!/\\(?:square|Box|blacksquare)\s*(?:\$|\\\))$/.test(last.text)) {
      last.text += ' $\\square$';
    }
  }
  const headingNode = node.heading(head);
  if (styleName === 'remark') headingNode.styleHint = 'remark';
  return [headingNode, ...parts.map(({kind,text}) => node[kind](text))];
}

const make=(label,counter,style='text')=>({label,counter,style,scope:'section',parse});
function star(label, style) {
  return {label, counter:false, style, scope:'section', parse};
}

export default {
  theorem:make('Theorem','theorem','emphasis'),
  lemma:make('Lemma','theorem','emphasis'),
  corollary:make('Corollary','theorem','emphasis'),
  proposition:make('Proposition','theorem','emphasis'),
  assumption:make('Assumption','assumption'),
  definition:make('Definition','definition'),
  example:make('Example','example'),
  remark:make('Remark',false),
  proof:{...make('Proof',false), parse:(input,node)=>parse(input,node,true)},
  theoremstar:star('Theorem','emphasis'),
  lemmastar:star('Lemma','emphasis'),
  corollarystar:star('Corollary','emphasis'),
  propositionstar:star('Proposition','emphasis'),
  definitionstar:star('Definition','text'),
  remarkstar:star('Remark','text'),
  theoremstyle:{
    label:'Theorem style', counter:false,
    parse({title,body}) {
      const spec = (title || body).trim();
      const named = /^(plain|definition|remark)$/i.exec(spec);
      if (named) {
        styles.current = named[1].toLowerCase();
        styles.custom.delete('custom');
        return [{type:'text', text:'Theorem style: ' + styles.current, indent:0}];
      }
      const custom = /^([A-Za-z][A-Za-z0-9-]{0,31})\s+body=(text|emphasis)$/.exec(spec);
      if (!custom) throw Error('Expected plain, definition, remark, or Name body=text|emphasis');
      styles.current = 'custom';
      styles.custom.set('custom', {name:custom[1], body:custom[2]});
      return [{type:'text', text:'Theorem style: ' + custom[1], indent:0}];
    }
  }
};
