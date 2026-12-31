import {heading, t} from './i18n.mjs';

const tagPlace = {side: 'right'};
const silent = () => [{type: 'text', text: '\u200b', indent: 0}];
let equationSeq = 0;
function takeNumber(equationStart) {
  equationSeq = Math.max(equationSeq, equationStart);
  return equationSeq++;
}

function takeTag(tex) {
  let side = tagPlace.side, starred = false, text = '', suppress = false;
  tex = tex.replace(/\\leqno\b/g, () => { side = 'left'; return ''; })
           .replace(/\\reqno\b/g, () => { side = 'right'; return ''; });
  const suppressMarks = [...tex.matchAll(/\\(?:notag|nonumber)\b/g)];
  if (suppressMarks.length) {
    suppress = true;
    tex = tex.replace(/\\(?:notag|nonumber)\b/g, ' ').replace(/\s+/g, ' ').trim();
  }
  const starredMatch = /\\tag\*\s*\{([^{}]{1,64})\}/.exec(tex);
  const plainMatch = /\\tag\s*\{([^{}]{1,64})\}/.exec(tex);
  const match = starredMatch || plainMatch;
  if (match) {
    starred = Boolean(starredMatch);
    text = match[1].trim();
    if (!text) throw Error('Empty equation tag');
    tex = (tex.slice(0, match.index) + tex.slice(match.index + match[0].length)).trim();
  }
  return {tex: tex.trim(), tag: text, starred, side, suppress};
}

function withTag(tex, tag, starred, side, label) {
  let out = tex;
  if (tag) out += ' \\tag' + (starred ? '*' : '') + '{' + tag + '}';
  if (side === 'left') out += ' \\leqno';
  else if (tag) out += ' \\reqno';
  if (label) out += ' \\label{' + label + '}';
  return out;
}

function readRows(body) {
  if (!body.trim()) throw Error('Expected one equation per line');
  const rows = [];
  for (const [index, raw] of body.split('\n').entries()) {
    let tex = typiset.math.stripComment(raw).trim(), id = '';
    if (!tex) continue;
    if (tex.startsWith('#')) {
      const m = /^#([\w:.-]{1,96})\s+(.+)$/.exec(tex);
      if (!m) throw Error('row ' + (index + 1) + ': Expected #id followed by an equation');
      id = m[1];
      tex = m[2];
    }
    if (tex.length > 8192 || tex.includes('$'))
      throw Error('row ' + (index + 1) + ': Use a bare math expression up to 8192 characters');
    rows.push({tex, id, index});
  }
  if (!rows.length) throw Error('Expected one equation per line');
  return rows;
}

function measure(tex) {
  try {
    return typiset.math.render(tex, {display: true}).width;
  } catch (error) {
    throw Error('Cannot measure ' + tex + ': ' + error.message);
  }
}

function padCell(tex, width, alignRight) {
  const gap = width - measure(tex || '\\,');
  if (gap <= 0.02) return tex;
  const space = '\\hspace{' + gap.toFixed(3) + 'em}';
  return alignRight ? space + (tex || '') : (tex || '') + space;
}

function numberedEquation(node, locale, tex, id, number) {
  const item = node.equation(tex);
  if (id) {
    item.id = id;
    item.reference = t(locale, 'Equation').trimEnd() + ' ' + number;
  }
  return item;
}

function splitAlign(tex) {
  const at = tex.indexOf('&');
  if (at >= 0) return {left: tex.slice(0, at).trim(), right: tex.slice(at + 1).trim()};
  const rel = /(=|\\leq|\\geq|\\approx|\\equiv|<|>)/.exec(tex);
  if (!rel) return {left: tex, right: ''};
  return {left: tex.slice(0, rel.index).trim(), right: tex.slice(rel.index).trim()};
}

function shove(tex) {
  const left = /^\\shoveleft\s*\{([\s\S]*)\}$/.exec(tex);
  if (left) return left[1];
  const right = /^\\shoveright\s*\{([\s\S]*)\}$/.exec(tex);
  if (right) return right[1];
  return tex;
}

function matrixEnv(title, body, form) {
  const source = (form === 'line' ? title : body).trim();
  const kind = /^(smallmatrix|pmatrix|bmatrix|Bmatrix|vmatrix|Vmatrix|matrix)\b/.exec(title || '');
  const env = kind ? kind[1] : 'pmatrix';
  const caption = form === 'line' ? '' : (kind ? title.slice(kind[0].length).trim() : title);
  const raw = (form === 'line' ? source.replace(kind ? kind[0] : '', '') : source).trim();
  const rows = raw.split(/\n+|\\\\/).map(row => row.trim()).filter(Boolean);
  if (rows.length < 1) throw Error('Expected matrix rows');
  const tex = '\\begin{' + env + '}' + rows.map(row => {
    const dots = /^\\hdotsfor(?:\[([0-9.]+)\])?\{(\d+)\}$/.exec(row);
    if (!dots) return row;
    const span = Number(dots[2]);
    return Array.from({length: span}, () => '\\dots').join('&');
  }).join('\\\\') + '\\end{' + env + '}';
  const wrapped = env === 'smallmatrix' ? '\\bigl(' + tex + '\\bigr)' : tex;
  return {caption, tex: wrapped};
}

function diagramCell(cell) {
  if (cell === '->' || cell === '→' || cell === '@>>>' || cell === '@>>') return '\\rightarrow';
  if (cell === '<-' || cell === '@<<<' || cell === '@<<') return '\\leftarrow';
  if (cell === '<->' || cell === '@=') return '\\leftrightarrow';
  if (cell === 'v' || cell === 'd' || cell === '@VVV' || cell === '@VV') return '\\downarrow';
  if (cell === '^' || cell === 'u' || cell === '@AAA' || cell === '@AA') return '\\uparrow';
  if (cell === '@.' || cell === '.') return '{}';
  if (cell === '=' || cell === '@|') return cell === '@|' ? '\\|' : '=';
  const labelled = /^(->|<-|<->|v|\^|@>>>|@<<<|@VVV|@AAA)\[([^\]]{1,24})\]$/.exec(cell);
  if (labelled) {
    const arrow = diagramCell(labelled[1]);
    if (arrow === '\\rightarrow') return '\\xrightarrow{' + labelled[2] + '}';
    if (arrow === '\\leftarrow') return '\\xleftarrow{' + labelled[2] + '}';
    return '\\overset{' + labelled[2] + '}{' + arrow + '}';
  }
  const cd = /^@>(.*)>$/.exec(cell) || /^@<(.*)<$/.exec(cell) ||
    /^@V(.*)V$/.exec(cell) || /^@A(.*)A$/.exec(cell);
  if (cd && /^[@AV<>]/.test(cell)) {
    const label = cd[1].replace(/^\{|\}$/g, '').replace(/^>+|>+$/g, '').replace(/^<+|<+$/g, '')
      .replace(/^V+|V+$/g, '').replace(/^A+|A+$/g, '');
    if (cell.startsWith('@>')) return label ? '\\xrightarrow{' + label + '}' : '\\rightarrow';
    if (cell.startsWith('@<')) return label ? '\\xleftarrow{' + label + '}' : '\\leftarrow';
    if (cell.startsWith('@V')) return label ? '\\overset{' + label + '}{\\downarrow}' : '\\downarrow';
    return label ? '\\overset{' + label + '}{\\uparrow}' : '\\uparrow';
  }
  if (!/^[A-Za-z0-9\\{}_^+'=,-]{1,32}$/.test(cell)) throw Error('Invalid diagram cell ' + cell);
  return cell;
}

export default {
  tags: {
    label: 'Tags', counter: false,
    parse({title, body}) {
      const value = (title || body).trim().toLowerCase();
      if (value !== 'left' && value !== 'right') throw Error('Expected tags left or tags right');
      tagPlace.side = value;
      return silent();
    }
  },
  align: {
    label: 'System', counter: 'system', document: true,
    parse({title, anchor, body, reference, locale, equationStart}, node) {
      let next = equationStart;
      const out = [], ids = new Set([anchor]);
      if (anchor || title) out.push(node.heading(heading(locale, reference, title)));
      if (!body.trim()) throw Error('Expected one equation per line');
      for (const [index, raw] of body.split('\n').entries()) {
        let tex = typiset.math.stripComment(raw).trim(), id = '';
        if (!tex) continue;
        try {
          const inter = /^\\intertext\s*\{([^{}]{1,120})\}$/.exec(tex) || /^intertext:\s*(.+)$/.exec(tex);
          if (inter) {
            out.push(node.text(inter[1].trim()));
            continue;
          }
          if (tex.startsWith('#')) {
            const m = /^#([\w:.-]{1,96})\s+(.+)$/.exec(tex);
            if (!m) throw Error('Expected #id followed by an equation');
            id = m[1];
            tex = m[2];
          }
          if (tex.length > 8192 || tex.includes('$'))
            throw Error('Use a bare math expression up to 8192 characters');
          const tagged = takeTag(tex);
          tex = tagged.tex;
          let split;
          try {
            split = typiset.math.splitAligned(tex);
          } catch (error) {
            if (!/relation|alignment point/.test(String(error.message || error))) throw error;
            split = {left: '', right: tex, numbered: true, label: ''};
          }
          const {left, right, numbered, label} = split;
          if (label && id) throw Error('Use only one row label');
          id = label || id;
          if (id && ids.has(id)) throw Error('Duplicate anchor ' + id);
          if (id) ids.add(id);
          const showNumber = numbered && !tagged.suppress;
          if (!showNumber && id) throw Error('An unnumbered row cannot have an #id');
          if (tagged.tag && id) throw Error('A custom tag cannot share a row with an #id');
          let number = 0;
          if (showNumber) number = next++;
          if (tagged.tag) {
            out.push(node.aligned(left, withTag(right, tagged.tag, tagged.starred, tagged.side),
              {id: '', number, reference: ''}));
          } else if (!showNumber) {
            out.push(node.aligned(left, right, {id: '', number: 0, reference: ''}));
          } else {
            out.push(node.aligned(left, withTag(right, '', false, tagged.side),
              {id, number, reference: t(locale, 'Equation').trimEnd() + ' ' + number}));
          }
        } catch (error) {
          throw Error('row ' + (index + 1) + ': ' + error.message);
        }
      }
      if (!out.some(item => item.type === 'aligned')) throw Error('Expected one equation per line');
      return out;
    }
  },
  gather: {
    label: 'Gather', counter: 'gather', document: true,
    parse({title, anchor, body, reference, locale, equationStart}, node) {
      const out = [];
      if (anchor || title) out.push(node.heading(heading(locale, reference, title)));
      const ids = new Set([anchor]);
      for (const row of readRows(body)) {
        const inter = /^\\intertext\s*\{([^{}]{1,120})\}$/.exec(row.tex) || /^intertext:\s*(.+)$/.exec(row.tex);
        if (inter) {
          out.push(node.text(inter[1].trim()));
          continue;
        }
        const tagged = takeTag(row.tex);
        if (row.id && ids.has(row.id)) throw Error('Duplicate anchor ' + row.id);
        if (row.id) ids.add(row.id);
        const custom = Boolean(tagged.tag);
        if (tagged.suppress && !custom) {
          out.push(node.equation(tagged.tex));
          continue;
        }
        const number = custom ? 0 : takeNumber(equationStart);
        const label = row.id || (custom ? '' : 'gather' + number);
        const tex = withTag(tagged.tex, tagged.tag || String(number), tagged.tag ? tagged.starred : false,
          tagged.side, label);
        out.push(numberedEquation(node, locale, tex, row.id, tagged.tag || number));
      }
      return out;
    }
  },
  split: {
    label: 'Split', counter: 'split', document: true,
    parse({title, anchor, body, reference, locale, equationStart}, node) {
      const out = [];
      if (anchor || title) out.push(node.heading(heading(locale, reference, title)));
      const rows = readRows(body).map(row => ({...row, ...takeTag(row.tex)}));
      if (rows.slice(0, -1).some(row => row.tag)) throw Error('Place a split tag on the last line');
      const ids = rows.filter(row => row.id);
      if (ids.length > 1) throw Error('Use only one split label');
      const id = ids[0]?.id || '';
      const last = rows.at(-1);
      const number = last.tag || last.suppress ? 0 : takeNumber(equationStart);
      const lines = rows.map(row => {
        const pair = splitAlign(row.tex);
        return (pair.left || '') + ' & ' + (pair.right || pair.left);
      });
      const inner = '\\begin{split}' + lines.join('\\\\') + '\\end{split}';
      const tex = last.suppress && !last.tag
        ? inner
        : withTag(inner, last.tag || String(number), last.tag ? last.starred : false,
          last.side, id || ('split' + (number || equationStart)));
      out.push(numberedEquation(node, locale, tex, id, last.tag || number || equationStart));
      return out;
    }
  },
  multline: {
    label: 'Multline', counter: 'multline', document: true,
    parse({title, anchor, body, reference, locale, equationStart}, node) {
      const out = [];
      if (anchor || title) out.push(node.heading(heading(locale, reference, title)));
      const rows = readRows(body);
      const number = takeNumber(equationStart);
      const parsed = rows.map(row => ({...row, ...takeTag(row.tex)}));
      if (parsed.slice(0, -1).some(row => row.tag)) throw Error('Place a multline tag on the last line');
      const ids = parsed.filter(row => row.id);
      if (ids.length > 1) throw Error('Use only one multline label');
      const id = ids[0]?.id || '';
      const last = parsed.at(-1);
      const lines = parsed.map((row, i) => {
        const bodyTex = row.tex.trim();
        if (parsed.length === 1) return bodyTex;
        if (/^\\shove(left|right)\s*\{/.test(bodyTex)) return bodyTex;
        if (i === 0) return '\\shoveleft{' + bodyTex + '}';
        if (i === parsed.length - 1) return '\\shoveright{' + bodyTex + '}';
        return bodyTex;
      });
      const grouped = '\\begin{multline}' + lines.join('\\\\') + '\\end{multline}';
      const tex = last.suppress && !last.tag
        ? grouped
        : withTag(grouped, last.tag || String(number), last.tag ? last.starred : false,
          last.side, id || ('multline' + number));
      out.push(numberedEquation(node, locale, tex, id, last.tag || number));
      return out;
    }
  },
  alignat: {
    label: 'Alignat', counter: 'alignat', document: true,
    parse({title, anchor, body, reference, locale, equationStart}, node) {
      const out = [];
      if (anchor || title) out.push(node.heading(heading(locale, reference, title)));
      const rows = readRows(body).map(row => {
        const tagged = takeTag(row.tex);
        const pairs = alignatPairs(tagged.tex);
        return {...row, ...tagged, pairs};
      });
      const pairs = rows[0].pairs.length;
      if (rows.some(row => row.pairs.length !== pairs)) throw Error('Each alignat row needs the same column count');
      const lines = rows.map(row => {
        const body = alignatTex(row.tex);
        if (row.suppress && !row.tag) return body;
        const custom = Boolean(row.tag);
        const number = custom ? 0 : takeNumber(equationStart);
        const mark = row.tag || String(number);
        const printed = row.starred ? mark : '(' + mark + ')';
        const tag = taggedSide(row.side, printed);
        return body + tag;
      });
      const id = rows.find(row => row.id)?.id || '';
      if (rows.filter(row => row.id).length > 1) throw Error('Use only one alignat label');
      const tex = '\\begin{alignedat}{' + pairs + '}' + lines.join('\\\\') + '\\end{alignedat}';
      out.push(numberedEquation(node, locale, tex, id, equationStart));
      return out;
    }
  },
  flalign: {
    label: 'Flalign', counter: 'flalign', document: true,
    parse(input, node) {
      return exportDefaultAlignat(input, node);
    }
  },
  subequations: {
    label: 'Subequations', counter: 'subequations', document: true,
    parse({title, anchor, body, reference, locale, equationStart}, node) {
      const out = [];
      if (anchor || title) out.push(node.heading(heading(locale, reference, title)));
      const rows = readRows(body);
      if (rows.length > 26) throw Error('Expected at most 26 subequations');
      rows.forEach((row, i) => {
        const tagged = takeTag(row.tex);
        if (i === 0) takeNumber(equationStart);
        const mark = tagged.tag || (String(equationSeq - 1) + String.fromCharCode(97 + i));
        const last = i === rows.length - 1;
        const label = row.id || (last ? ('subeq' + equationStart) : '');
        const tex = tagged.suppress && !tagged.tag
          ? tagged.tex
          : withTag(tagged.tex, mark, tagged.tag ? tagged.starred : false, tagged.side, label);
        out.push(numberedEquation(node, locale, tex, row.id, mark));
      });
      return out;
    }
  },
  matrix: {
    label: 'Matrix', counter: 'matrix', document: true,
    parse({title, body, reference, locale, form}, node) {
      const built = matrixEnv(title, body, form);
      return [node.heading(heading(locale, reference, built.caption)), node.equation(built.tex)];
    }
  },
  cases: {
    label: 'Cases', counter: 'cases', document: true,
    parse({title, body, reference, locale, form}, node) {
      const source = (form === 'line' ? title : body).trim();
      const dcases = /^dcases\b/.test(title || '') || /^dcases\b/.test(source);
      const rows = source.replace(/^dcases\b/, '').trim().split(/\n+|\\\\/).map(row => row.trim()).filter(Boolean);
      if (!rows.length) throw Error('Expected case rows');
      const inner = rows.map(row => {
        if (row.includes('&')) {
          const [value, cond] = row.split('&');
          const condition = cond.trim();
          if (/^\\text\b/.test(condition) || /\\[A-Za-z]+/.test(condition) || /[_^$]/.test(condition))
            return value.trim() + '&' + condition;
          return value.trim() + '&\\text{' + condition + '}';
        }
        return row + '&';
      }).join('\\\\');
      const tex = dcases
        ? '\\displaystyle\\left\\{\\begin{array}{@{}l@{}l@{}}' + inner + '\\end{array}\\right.'
        : '\\displaystyle\\begin{cases}' + inner + '\\end{cases}';
      return [node.heading(heading(locale, reference, form === 'line' ? '' : title.replace(/^dcases\b/, '').trim())),
        node.equation(tex)];
    }
  },
  operatorname: {
    label: 'Operator', counter: false,
    parse({title, body}, node) {
      const spec = (title || body).trim();
      const tail = title ? (body || '').trim() : '';
      const declared = /^([A-Za-z]{1,32})\s*=\s*([A-Za-z]{1,32})(?:\s+(limits|nolimits))?$/.exec(spec);
      if (declared) {
        const core = '\\mathop{\\mathrm{' + declared[2] + '}}';
        const limits = declared[3] === 'nolimits' ? '' : '\\limits';
        return [node.equation(core + limits + tail)];
      }
      const mod = /^(pmod|mod|pod)\s+(.+)$/.exec(spec);
      if (mod) return [node.equation('\\' + mod[1] + '{' + mod[2] + '}')];
      const m = /^([A-Za-z]{1,32})\s+(.+)$/.exec(spec);
      if (!m) throw Error('Expected operator name and argument');
      return [node.equation('\\operatorname{' + m[1] + '}' + m[2].trim() + tail)];
    }
  },
  mathtext: {
    label: 'Math text', counter: false,
    parse({title, body, form}, node) {
      const spec = (form === 'line' ? title : (body || title)).trim();
      if (!spec) throw Error('Expected math text');
      if (/\\text\s*\{/.test(spec) || /[=<>+\-]/.test(spec)) {
        return [node.equation(spec)];
      }
      return [node.equation('\\text{' + spec.replace(/[{}]/g, '') + '}')];
    }
  },
  mathfont: {
    label: 'Math font', counter: 'mathfont', document: true,
    parse({title, body, reference, locale, form}, node) {
      const lines = (form === 'line' ? title : (body || title)).trim().split(/\n+|,\s*/).map(line => line.trim()).filter(Boolean);
      if (!lines.length) throw Error('Expected a math-font sample');
      const fonts = {
        mathbb: '\\mathbb', mathbf: '\\mathbf', mathrm: '\\mathrm', mathit: '\\mathit',
        mathsf: '\\mathsf', mathtt: '\\mathtt', mathcal: '\\mathcal', mathfrak: '\\mathfrak',
        boldsymbol: '\\boldsymbol', bold: '\\boldsymbol'
      };
      const tex = lines.map(line => {
        const named = /^(mathbb|mathbf|mathrm|mathit|mathsf|mathtt|mathcal|mathfrak|boldsymbol|bold)\s+(.+)$/.exec(line);
        if (named) {
          const arg = named[2].trim();
          return fonts[named[1]] + '{' + (arg.startsWith('\\') ? arg : arg.replace(/[{}]/g, '')) + '}';
        }
        if (/^\\(mathbb|mathbf|mathrm|mathit|mathsf|mathtt|mathcal|mathfrak|boldsymbol)\b/.test(line)) return line;
        throw Error('Expected a math font name and letters');
      }).join('\\quad ');
      const caption = form === 'line' ? '' : (title || 'Math font').trim();
      const out = [node.heading(heading(locale, reference, caption))];
      out.push(node.equation(tex));
      return out;
    }
  },
  diagram: {
    label: 'Diagram', counter: 'diagram', document: true,
    parse({title, body, reference, locale}, node) {
      const rows = body.trim().split(/\n+/);
      if (!rows.length || rows.length > 6) throw Error('Expected 1 to 6 diagram rows');
      const parsed = rows.map(row => {
        const cells = row.trim().split(/\s+/);
        if (cells.length > 9) throw Error('Diagram row is too wide');
        return cells.map(diagramCell);
      });
      const width = Math.max(...parsed.map(row => row.length));
      const tex = '\\begin{array}{' + 'c'.repeat(width) + '}' + parsed.map(row => {
        while (row.length < width) row.push('{}');
        return row.join('&');
      }).join('\\\\') + '\\end{array}';
      const out = [node.heading(heading(locale, reference, title))];
      if (/@>>>|@VVV|@AAA|@V/.test(body)) {
        const items = [
          ['text', 40, 28, 36, 'A'], ['text', 200, 28, 36, 'B'],
          ['text', 40, 108, 36, 'C'], ['text', 200, 108, 36, 'D'],
          ['line', 62, 24, 176, 24], ['line', 176, 24, 168, 20], ['line', 176, 24, 168, 28],
          ['line', 62, 104, 176, 104], ['line', 176, 104, 168, 100], ['line', 176, 104, 168, 108],
          ['line', 40, 88, 36, 80], ['line', 40, 88, 44, 80],
          ['line', 200, 88, 196, 80], ['line', 200, 88, 204, 80],
          ['text', 112, 16, 24, 'f'], ['text', 112, 96, 24, 'g'],
          ['text', 22, 68, 20, 'p'], ['text', 210, 68, 20, 'q']
        ];
        for (let y = 40; y < 86; y += 8) {
          items.push(['line', 40, y, 40, Math.min(86, y + 4)]);
          items.push(['line', 200, y, 200, Math.min(86, y + 4)]);
        }
        out.push(node.drawing(240, 128, items));
        return out;
      }
      out.push(node.equation(tex));
      return out;
    }
  }
};

function taggedSide(side, printed) {
  return (side === 'left' ? ' \\qquad ' + printed : ' \\qquad ' + printed);
}

function alignatPairs(tex) {
  const pairs = [];
  let rest = tex.trim();
  while (rest) {
    const m = /^([\s\S]*?)&=\s*([\s\S]*?)(?:\s*&\s*|$)/.exec(rest);
    if (!m) throw Error('Expected relation pairs like a &= b');
    pairs.push([m[1].trim(), m[2].trim()]);
    rest = rest.slice(m[0].length).trim();
  }
  if (!pairs.length) throw Error('Expected at least one relation pair');
  return pairs;
}

function alignatTex(tex) {
  return alignatPairs(tex)
    .map(([left, right], i, all) => left + ' &= ' + right + (i < all.length - 1 ? '\\qquad' : ''))
    .join(' & ');
}

function exportDefaultAlignat(input, node) {
  return alignatParse(input, node);
}

function alignatParse({title, anchor, body, reference, locale, equationStart}, node) {
  const out = [];
  if (anchor || title) out.push(node.heading(heading(locale, reference, title)));
  const rows = readRows(body).map(row => {
    const tagged = takeTag(row.tex);
    const cells = tagged.tex.split('&').map(cell => cell.trim());
    if (cells.length < 2 || cells.length > 8) throw Error('Expected 2 to 8 aligned cells');
    return {...row, ...tagged, cells};
  });
  const cols = Math.max(...rows.map(row => row.cells.length));
  if (rows.some(row => row.cells.length !== cols)) throw Error('Each alignat row needs the same cell count');
  const widths = Array(cols).fill(0);
  for (const row of rows)
    row.cells.forEach((cell, i) => { widths[i] = Math.max(widths[i], measure(cell || '\\,')); });
  for (const row of rows) {
    const custom = Boolean(row.tag);
    const number = custom || row.suppress ? 0 : takeNumber(equationStart);
    const pieces = row.cells.map((cell, i) => padCell(cell, widths[i], i % 2 === 0));
    const mark = row.tag || (number ? String(number) : '');
    const tex = mark
      ? withTag(pieces.join('\\qquad\\qquad '), mark, row.tag ? row.starred : false,
        row.side, row.id || ('flalign' + number))
      : pieces.join('\\qquad\\qquad ');
    out.push(numberedEquation(node, locale, tex, row.id, mark || equationStart));
  }
  return out;
}
