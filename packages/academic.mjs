import {academicHeading} from './i18n.mjs';

// Shared academic counters are local to the package.
// A display can follow a paragraph immediately. Keep the ending mark
// inside the last node, including when the proof ends with a display.
const styles = {
  current: 'plain',
  custom: new Map(),
  names: new Map()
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

function parse({title,body,reference,config,locale}, node, proof=false) {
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
    if (qed === 'here') {
      last.text += last.kind === 'equation' ? '\\qquad\\square' : ' $\\square$';
    } else if (last.kind === 'equation' && mark) {
      if (!/\\(?:square|Box|blacksquare)(?:\s*\\label\{[^}]+\})?$/.test(last.text))
        last.text += '\\quad\\square';
    } else if (qed === 'display' && last.kind !== 'equation') {
      parts.push({kind:'equation', text:'\\square'});
    } else if (qed === 'last') {
      last.text += last.kind === 'equation' ? '\\quad\\square' : ' $\\square$';
    } else if (!/\\(?:square|Box|blacksquare)\s*(?:\$|\\\))$/.test(last.text)) {
      last.text += ' $\\square$';
    }
  }
  const headingNode = (styleName === 'remark' || custom?.head === 'emphasis')
    ? node.emphasis(head)
    : node.heading(head);
  if (styleName === 'remark') headingNode.styleHint = 'remark';
  return [headingNode, ...parts.map(({kind,text}) => node[kind](text))];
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
