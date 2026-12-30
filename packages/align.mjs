import {heading, t} from './i18n.mjs';

const tagPlace = {side: 'right'};
const silent = () => [{type: 'text', text: '\u200b', indent: 0}];
let equationSeq = 0;
function takeNumber(equationStart) {
  equationSeq = Math.max(equationSeq, equationStart);
  return equationSeq++;
}

function takeTag(tex) {
  let side = tagPlace.side, starred = false, text = '';
  tex = tex.replace(/\\leqno\b/g, () => { side = 'left'; return ''; })
           .replace(/\\reqno\b/g, () => { side = 'right'; return ''; });
  const starredMatch = /\\tag\*\s*\{([^{}]{1,64})\}/.exec(tex);
  const plainMatch = /\\tag\s*\{([^{}]{1,64})\}/.exec(tex);
  const match = starredMatch || plainMatch;
  if (match) {
    starred = Boolean(starredMatch);
    text = match[1].trim();
    if (!text) throw Error('Empty equation tag');
    tex = (tex.slice(0, match.index) + tex.slice(match.index + match[0].length)).trim();
  }
  return {tex: tex.trim(), tag: text, starred, side};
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
    item.reference = t(locale, 'Equation') + number;
  }
  return item;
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
          const {left, right, numbered, label} = typiset.math.splitAligned(tex);
          if (label && id) throw Error('Use only one row label');
          id = label || id;
          if (id && ids.has(id)) throw Error('Duplicate anchor ' + id);
          if (id) ids.add(id);
          if (!numbered && id) throw Error('An unnumbered row cannot have an #id');
          if (tagged.tag && id) throw Error('A custom tag cannot share a row with an #id');
          let number = 0;
          if (numbered) number = next++;
          if (tagged.tag) {
            out.push(node.aligned(left, withTag(right, tagged.tag, tagged.starred, tagged.side),
              {id: '', number, reference: ''}));
          } else {
            out.push(node.aligned(left, right, {id, number: numbered ? number : 0,
              reference: numbered ? t(locale, 'Equation') + number : ''}));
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
        const tagged = takeTag(row.tex);
        if (row.id && ids.has(row.id)) throw Error('Duplicate anchor ' + row.id);
        if (row.id) ids.add(row.id);
        const custom = Boolean(tagged.tag);
        const number = custom ? 0 : takeNumber(equationStart);
        const label = row.id || (custom ? '' : 'gather' + number);
        const tex = withTag(tagged.tex, tagged.tag || String(number), tagged.tag ? tagged.starred : false,
          tagged.side, label);
        out.push(numberedEquation(node, locale, tex, row.id, tagged.tag || number));
      }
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
      const tex = withTag('\\begin{gathered}' + parsed.map(row => row.tex).join('\\\\') + '\\end{gathered}',
        last.tag || String(number), last.tag ? last.starred : false, last.side, id || ('multline' + number));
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
        const cells = tagged.tex.split('&').map(cell => cell.trim());
        if (cells.length < 2 || cells.length > 8) throw Error('Expected 2 to 8 aligned cells');
        return {...row, ...tagged, cells};
      });
      const cols = Math.max(...rows.map(row => row.cells.length));
      if (rows.some(row => row.cells.length !== cols)) throw Error('Each alignat row needs the same cell count');
      if (cols % 2) throw Error('alignat rows need relation pairs');
      const lines = rows.map(row => {
        const custom = Boolean(row.tag);
        const number = custom ? 0 : takeNumber(equationStart);
        const mark = row.tag || String(number);
        return row.cells.join(' & ') + ' \\qquad (' + mark + ')';
      });
      const pairs = cols / 2;
      const id = rows.find(row => row.id)?.id || '';
      if (rows.filter(row => row.id).length > 1) throw Error('Use only one alignat label');
      const tex = '\\begin{alignedat}{' + pairs + '}' + lines.join('\\\\') + '\\end{alignedat}';
      out.push(numberedEquation(node, locale, tex, id, equationStart));
      return out;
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
        const label = last ? (row.id || ('subeq' + equationStart)) : '';
        const tex = withTag(tagged.tex, mark, tagged.tag ? tagged.starred : false, tagged.side, label);
        out.push(numberedEquation(node, locale, tex, row.id, mark));
      });
      return out;
    }
  },
  matrix: {
    label: 'Matrix', counter: 'matrix', document: true,
    parse({title, body, reference, locale, form}, node) {
      const source = (form === 'line' ? title : body).trim();
      const kind = /^(pmatrix|bmatrix|Bmatrix|vmatrix|Vmatrix|matrix)\b/.exec(title || '');
      const env = kind ? kind[1] : 'pmatrix';
      const caption = form === 'line' ? '' : (kind ? title.slice(kind[0].length).trim() : title);
      const rows = (form === 'line' ? source.replace(kind ? kind[0] : '', '') : source)
        .trim().split(/\n+|\\\\/).map(row => row.trim()).filter(Boolean);
      if (rows.length < 1) throw Error('Expected matrix rows');
      const tex = '\\begin{' + env + '}' + rows.join('\\\\') + '\\end{' + env + '}';
      return [node.heading(heading(locale, reference, caption)), node.equation(tex)];
    }
  },
  cases: {
    label: 'Cases', counter: 'cases', document: true,
    parse({title, body, reference, locale, form}, node) {
      const rows = (form === 'line' ? title : body).trim().split(/\n+|\\\\/).map(row => row.trim()).filter(Boolean);
      if (!rows.length) throw Error('Expected case rows');
      const tex = '\\begin{cases}' + rows.map(row => row.includes('&') ? row : row + '&').join('\\\\') +
        '\\end{cases}';
      return [node.heading(heading(locale, reference, form === 'line' ? '' : title)), node.equation(tex)];
    }
  },
  operatorname: {
    label: 'Operator', counter: false,
    parse({title}, node) {
      const m = /^([A-Za-z]{1,32})\s+(.+)$/.exec(title.trim());
      if (!m) throw Error('Expected operator name and argument');
      return [node.equation('\\operatorname{' + m[1] + '}' + m[2])];
    }
  },
  mathtext: {
    label: 'Math text', counter: false,
    parse({title}, node) {
      if (!title.trim()) throw Error('Expected math text');
      return [node.equation('\\text{' + title.trim().replace(/[{}]/g, '') + '}')];
    }
  },
  diagram: {
    label: 'Diagram', counter: 'diagram', document: true,
    parse({title, body, reference, locale}, node) {
      const rows = body.trim().split(/\n+/);
      if (!rows.length || rows.length > 6) throw Error('Expected 1 to 6 diagram rows');
      const tex = '\\begin{array}{ccccc}' + rows.map(row => {
        const cells = row.trim().split(/\s+/);
        if (cells.length > 9) throw Error('Diagram row is too wide');
        return cells.map(cell => {
          if (cell === '->' || cell === '→') return '\\rightarrow';
          if (cell === '<-') return '\\leftarrow';
          if (cell === '<->') return '\\leftrightarrow';
          if (cell === 'v' || cell === 'd') return '\\downarrow';
          if (cell === '^' || cell === 'u') return '\\uparrow';
          if (cell === '.') return '{}';
          if (cell === '=') return '=';
          if (!/^[A-Za-z0-9\\{}_^+'-]{1,24}$/.test(cell)) throw Error('Invalid diagram cell ' + cell);
          return cell;
        }).join('&');
      }).join('\\\\') + '\\end{array}';
      return [node.heading(heading(locale, reference, title)), node.equation(tex)];
    }
  }
};
