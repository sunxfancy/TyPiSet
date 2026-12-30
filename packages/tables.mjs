import {heading} from './i18n.mjs';

// A '^' cell repeats the value above it. Charts read the expanded table.
export function expandSpans(rows) {
  const out = rows.map(row => [...row]);
  for (let r = 1; r < out.length; r++) {
    const prev = out[r - 1];
    for (let c = 0; c < out[r].length; c++) {
      if (out[r][c] === '^') out[r][c] = prev[c];
      else if (out[r][c] === '>') out[r][c] = out[r][c-1];
    }
  }
  return Object.freeze(out.map(row => Object.freeze(row)));
}

// Paste spreadsheet cells, pipe-separated rows, or simple comma-separated values.
export default {
  table: {
    label: 'Table', counter: 'table', document: true,
    parse({body, title, reference, locale}, n) {
      const lines = body.trim().split(/\n+/);
      const continued = /^continued:\s*(.*)$/.exec(lines[0]);
      if (continued) lines.shift();
      const spec = /^widths:\s*(.*)$/.exec(lines[0]);
      const widths = spec ? spec[1].split(',').map(item => item.trim()) : [];
      if (spec) {
        lines.shift();
        if (widths.join(',').length > 97) throw Error('Column specification exceeds 97 characters');
        for (const width of widths) {
          if (width === '*' || width === 'auto') continue;
          const match = /^[1-9]\d{0,3}\*?$/.exec(width);
          if (!match)
            throw Error('Invalid width "' + width + '". Expected 80, auto, * or 2*');
        }
      }
      const groups = /^groups:\s*(.*)$/.exec(lines[0] || '');
      if (groups) lines.shift();
      const sep = ['\t', '|', ','].find(s => lines[0]?.includes(s));
      if (!sep || lines.length < 2)
        throw Error('Expected a header and at least one data row');
      const out = [n.heading(heading(locale, reference, title))];
      let cols = 0, rule = false, joined = [];
      for (let [i, line] of lines.entries()) {
        if (line.trim() === '---') {
          if (out.length < 3 || rule) throw Error('Group rule must separate two data rows');
          rule = true;
          continue;
        }
        if (sep === '|') line = line.trim().replace(/^\||\|$/g, '');
        const cells = line.split(sep).map(c => c.trim());
        if (cells.length < 2 || cells.length > 16 ||
            cells.some(c => c.includes('|')) || !cells.some(Boolean))
          throw Error('Invalid table row ' + (i + 1));
        if (i === 0) {
          cols = cells.length;
          if (spec && widths.length !== cols)
            throw Error('Expected ' + cols + ' column widths');
        }
        if (cells.length !== cols) throw Error('Row ' + (i + 1) + ' needs ' + cols + ' columns');
        if (i === 1 && cells.every(c => /^-{3,}$/.test(c))) continue;
        if (out.length < 3 && cells.includes('^'))
          throw Error('A row span requires a preceding data row');
        const spans = cells.includes('>');
        if (spans && (!i || cells[0] === '>')) throw Error('Expected a data cell before >');
        for (let c = 1; c < cols; c++) {
          if (cells[c] === '>' && (!cells[c-1] || cells[c-1] === '^'))
            throw Error('A horizontal span requires a nonempty cell');
          if (joined[c] && (cells[c] === '^') !== (cells[c-1] === '^'))
            throw Error('Continue every column of a merged cell with ^');
        }
        joined = cells.map((cell,c) => cell === '>' || (cell === '^' && joined[c]));
        const grid = spans ? (rule ? 'span-rule' : 'span') : (rule ? 'rule' : '');
        out.push(n.row(cells, i === 0, i === 0 ? widths.join(',') : grid));
        rule = false;
      }
      if (rule) throw Error('Missing data row after group rule');
      if (out.length < 3) throw Error('Missing data rows');
      if (groups) {
        const labels = groups[1].split(sep).map(cell => cell.trim());
        if (labels.length !== cols || labels[0] === '>' ||
            labels.some(cell => !cell || cell === '^' || cell.includes('|')))
          throw Error('Expected one group per column, with > to extend the previous group');
        const grid = out[1].grid;
        out[1] = {...out[1], grid:'labels'};
        out.splice(1, 0, n.row(labels, true, grid));
      }
      if (continued) out[1] = {...out[1], continued:continued[1].trim()};
      return out;
    }
  }
};
