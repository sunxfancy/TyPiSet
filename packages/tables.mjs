import {heading} from './i18n.mjs';

const MARK = '\u200b';
const listed = [];

function mark(text) {
  return MARK + text + MARK;
}

export function stripMarks(value) {
  let text = String(value);
  while (text.startsWith(MARK)) {
    const end = text.indexOf(MARK, 1);
    if (end < 0) break;
    text = text.slice(end + 1);
  }
  return text;
}

// A '^' cell repeats the value above it. Charts read the expanded table.
export function expandSpans(rows) {
  const out = rows.map(row => row.map(stripMarks));
  for (let r = 1; r < out.length; r++) {
    const prev = out[r - 1];
    for (let c = 0; c < out[r].length; c++) {
      if (out[r][c] === '^') out[r][c] = prev[c];
      else if (out[r][c] === '>') out[r][c] = out[r][c-1];
    }
  }
  return Object.freeze(out.map(row => Object.freeze(row)));
}

function pack(parts) {
  return parts.filter(Boolean).join(';');
}

function splitRow(line, sep) {
  if (sep === '|') line = line.trim().replace(/^\||\|$/g, '');
  return line.split(sep).map(c => c.trim());
}

export default {
  table: {
    label: 'Table', counter: 'table', document: true,
    parse({body, title, reference, locale, anchor}, n) {
      const lines = body.trim().split(/\n+/);
      const continued = /^continued:\s*(.*)$/.exec(lines[0]);
      if (continued) lines.shift();
      let spec = null;
      let widths = [];
      let target = '';
      let natural = false;
      let columns = '';
      while (lines.length) {
        if (lines[0].trim() === 'fit: natural') {
          if (natural) throw Error('Duplicate table fit');
          natural = true;
          lines.shift();
          continue;
        }
        const widthSpec = /^widths:\s*(.*)$/.exec(lines[0]);
        if (widthSpec) {
          if (spec) throw Error('Duplicate widths');
          spec = widthSpec;
          widths = widthSpec[1].split(',').map(item => item.trim());
          lines.shift();
          if (widths.join(',').length > 97) throw Error('Column specification exceeds 97 characters');
          for (const width of widths) {
            if (width === '*' || width === 'auto' || /^[lcrpXLCRJAB]$/.test(width) || /^A\[[1-9]\d?\]$/.test(width)) continue;
            const match = /^[1-9]\d{0,3}\*?$/.exec(width);
            if (!match)
              throw Error('Invalid width "' + width + '". Expected 80, auto, *, 2*, l, c, r, p, X, L, C, R or A[n]');
          }
          continue;
        }
        if (/^width:\s*/.test(lines[0])) {
          if (target) throw Error('Duplicate table width');
          target = lines.shift().slice(6).trim();
          if (!/^(?:[1-9]\d{0,3}pt|[1-9]\d?%|100%)$/.test(target))
            throw Error('Expected table width as points or a percentage');
          continue;
        }
        if (/^columns:\s*/.test(lines[0])) {
          if (columns) throw Error('Duplicate column types');
          columns = lines.shift().slice(8).trim().replaceAll(' ', '');
          if (!/^[lcrpXLCRJN*]{2,16}$/.test(columns))
            throw Error('Expected column types from l, c, r, p, X, L, C, R, J, N and *');
          continue;
        }
        break;
      }
      const groups = /^groups:\s*(.*)$/.exec(lines[0] || '');
      if (groups) lines.shift();
      let firsthead = null, head = null, foot = null, lastfoot = null;
      const notes = new Map();
      while (lines.length) {
        const rule = /^(firsthead|head|foot|lastfoot):\s*(.*)$/.exec(lines[0]);
        if (rule) {
          lines.shift();
          const cells = rule[2];
          if (rule[1] === 'firsthead') firsthead = cells;
          else if (rule[1] === 'head') head = cells;
          else if (rule[1] === 'foot') foot = cells;
          else lastfoot = cells;
          continue;
        }
        const note = /^note\s+([A-Za-z][\w.-]{0,31}):\s*(.+)$/.exec(lines[0]);
        if (note) {
          lines.shift();
          if (notes.has(note[1])) throw Error('Duplicate table note ' + note[1]);
          notes.set(note[1], note[2]);
          continue;
        }
        break;
      }
      const sep = ['\t', '|', ','].find(s => lines[0]?.includes(s));
      if (!sep || lines.length < 2)
        throw Error('Expected a header and at least one data row');
      if (columns && spec && widths.length && columns.length !== widths.length)
        throw Error('Column types must match the width count');
      const out = [n.heading(heading(locale, reference, title))];
      listed.push({reference, title, anchor});
      let cols = 0, rule = false, joined = [], partial = '', ruleWidth = '';
      let pendingRule = null;
      const bodyNotes = [];
      for (let [i, line] of lines.entries()) {
        const cmid = /^(?:---|\\cmidrule)\s*(?:\(([lr]*)\))?\s*(?:\{?\s*([1-9]\d?)\s*-\s*([1-9]\d?)\s*\}?)?$/.exec(line.trim());
        const widthRule = /^(?:\\(top|mid|bottom)rule|rulewidth)(?:\s*\[?\s*((?:0|[1-9]\d{0,2})(?:\.\d+)?)\s*(?:pt)?\s*\]?)?$/.exec(line.trim());
        if (line.trim() === '---' || cmid || widthRule) {
          if (out.length < 2 || rule) throw Error('Group rule must separate two data rows');
          rule = true;
          if (cmid && cmid[2]) {
            if (Number(cmid[3]) < Number(cmid[2])) throw Error('Invalid partial rule');
            partial = cmid[2] + '-' + cmid[3];
            if (cmid[1]) partial += '/' + cmid[1];
          }
          if (widthRule && widthRule[2]) ruleWidth = String(Math.max(1, Math.round(Number(widthRule[2]) * 40)));
          pendingRule = {partial, ruleWidth, kind: widthRule?.[1] || ''};
          partial = '';
          ruleWidth = '';
          continue;
        }
        if (/^\\bigstrut\b/.test(line.trim()) && !line.includes('|') && !line.includes('\t') && !line.includes(',')) {
          pendingRule = {...(pendingRule || {}), strut: true};
          continue;
        }
        const cells = splitRow(line, sep);
        if (cells.length < 2 || cells.length > 16 ||
            cells.some(c => c.includes('|')) || !cells.some(Boolean))
          throw Error('Invalid table row ' + (i + 1) + ': ' + line);
        if (i === 0 || !cols) {
          cols = cells.length;
          if (spec && widths.length !== cols)
            throw Error('Expected ' + cols + ' column widths');
          if (columns && columns.length !== cols)
            throw Error('Expected ' + cols + ' column types');
        }
        if (cells.length !== cols) throw Error('Row ' + (i + 1) + ' needs ' + cols + ' columns');
        if (out.length === 2 && cells.every(c => /^-{3,}$/.test(c))) continue;
        if (out.length < 3 && cells.includes('^'))
          throw Error('A row span requires a preceding data row');
        const spans = cells.includes('>');
        if (spans && (out.length === 1 || cells[0] === '>')) throw Error('Expected a data cell before >');
        for (let c = 1; c < cols; c++) {
          if (cells[c] === '>' && (!cells[c-1] || cells[c-1] === '^' || stripMarks(cells[c-1]) === '^'))
            throw Error('A horizontal span requires a nonempty cell');
          if (joined[c] && ((cells[c] === '^') !== (cells[c-1] === '^')))
            throw Error('Continue every column of a merged cell with ^');
        }
        joined = cells.map((cell,c) => cell === '>' || (cell === '^' && joined[c]));
        const cooked = cells.map(cell => {
          const note = /\[\^([A-Za-z][\w.-]{0,31})\]/.exec(cell) ||
            /\\(?:footnote|tnote)\{([A-Za-z][\w.-]{0,31})\}/.exec(cell);
          if (!note) return cell;
          if (!notes.has(note[1])) throw Error('Undefined table note ' + note[1]);
          if (!bodyNotes.includes(note[1])) bodyNotes.push(note[1]);
          return cell.replace(note[0], '[' + (bodyNotes.indexOf(note[1]) + 1) + ']');
        });
        const tags = [];
        if (pendingRule?.partial) tags.push('cm=' + pendingRule.partial);
        if (pendingRule?.ruleWidth) tags.push('rw=' + pendingRule.ruleWidth);
        if (pendingRule?.kind) tags.push('rk=' + pendingRule.kind);
        if (pendingRule?.strut) tags.push('strut');
        pendingRule = null;
        for (let c = 0; c < cooked.length; c++) {
          const valign = /^(\^)([tcb])$/.exec(cooked[c]);
          if (valign) {
            cooked[c] = '^';
            tags.push('va' + c + '=' + valign[2]);
          }
          const colour = /^\\color\{#?([0-9A-Fa-f]{6})\}(.*)$/.exec(cooked[c]);
          const named = /^\\color\{(blue|red|black|navy)\}(.*)$/.exec(cooked[c]);
          const palette = {blue:'1f4e79', red:'9b1c1c', black:'000000', navy:'1f4e79'};
          if (colour || named) {
            cooked[c] = ((colour || named)[2] || '').trim() || ' ';
            tags.push('fg' + c + '=' + (colour ? colour[1].toLowerCase() : palette[named[1]]));
          }
          const bg = /^\\cellcolor\{#?([0-9A-Fa-f]{6}|blue|red)\}(.*)$/.exec(cooked[c]);
          if (bg) {
            cooked[c] = (bg[2] || '').trim() || cooked[c];
            tags.push('bg' + c + '=' + (palette[bg[1]] || bg[1].toLowerCase()));
          }
          const delim = /^\\bigdelim\{([1-9]\d?)\}(?:\{(.+)\})?$/.exec(cooked[c]);
          if (delim) {
            cooked[c] = delim[2] || '}';
            tags.push('bd' + c + '=' + delim[1]);
            tags.push('mr' + c + '=' + delim[1]);
          }
          const multi = /^\\multirow(?:\[([tcb])\])?\{([1-9]\d?)\}(?:\{(\*|[1-9]\d{0,3}(?:pt)?)\})?(?:\[[^\]]*\])?\{([^}|]+)\}$/.exec(cooked[c]);
          if (multi) {
            cooked[c] = multi[4].trim() || ' ';
            tags.push('mr' + c + '=' + multi[2]);
            if (multi[1]) tags.push('vp' + c + '=' + multi[1]);
            if (multi[3]) tags.push('sw' + c + '=' + multi[3].replace(/pt$/, ''));
          }
          if (/^\\bigstrut(?:\[[bjt]\])?\b/.test(cooked[c])) {
            cooked[c] = cooked[c].replace(/^\\bigstrut(?:\[[bjt]\])?\b\s*/, '') || ' ';
            tags.push('strut');
          }
        }
        if (tags.length) cooked[0] = mark(pack(tags)) + cooked[0];
        const grid = spans ? (rule ? 'span-rule' : 'span') : (rule ? 'rule' : '');
        const header = out.length === 1;
        let track = '';
        if (header) {
          if (spec && widths.length) {
            track = widths.map(item =>
              item === 'X' || item === 'p' || /^[lcrLCRJA]$/.test(item) || /^A\[[1-9]\d?\]$/.test(item) ? '*' : item === 'auto' || item === 'N' ? 'auto' : item)
              .join(',');
          } else if (columns) {
            track = [...columns].map(c => (c === 'N' ? 'auto' : '*')).join(',');
          }
          const meta = [];
          if (natural) {
            if (track) throw Error('Natural fit requires automatic columns');
            meta.push('fit=natural');
          }
          if (target) meta.push('tw=' + target);
          const types = columns || (spec ? widths.map(w => /^[lcrpXLCRJN]$/.test(w) ? w : 'l').join('') : '');
          if (types && /[crpXLCRJN]/.test(types))
            meta.push('ct=' + types.replaceAll('*', 'l').replaceAll('X', 'l').replaceAll('p', 'l').replaceAll('N', 'l')
              .replaceAll('L', 'l').replaceAll('C', 'c').replaceAll('R', 'r').replaceAll('J', 'l'));
          if (head) meta.push('ch=' + head.replaceAll('|', '\u200c').replaceAll(',', '\u200c'));
          if (foot) meta.push('ft=' + foot.replaceAll('|', '\u200c'));
          if (lastfoot) meta.push('lf=' + lastfoot.replaceAll('|', '\u200c'));
          if (meta.length) {
            const lead = stripMarks(cooked[0]);
            cooked[0] = mark(pack(meta)) + lead;
          }
        }
        out.push(n.row(cooked, header, header ? track : grid));
        rule = false;
      }
      if (rule || pendingRule) throw Error('Missing data row after group rule');
      if (out.length < 3) throw Error('Missing data rows');
      if (firsthead) {
        const headerIndex = out.findIndex(row => row.type === 'thead' && row.grid !== 'labels');
        const current = out[headerIndex].text.slice(1, -1).split('|').map(cell => cell.trim());
        const cells = splitRow(firsthead, firsthead.includes('|') ? '|' : sep);
        if (cells.length !== cols) throw Error('firsthead needs ' + cols + ' columns');
        const cont = (head ? splitRow(head, head.includes('|') ? '|' : sep) : current.map(stripMarks));
        if (cont.length !== cols) throw Error('head needs ' + cols + ' columns');
        const previous = current[0].startsWith(MARK)
          ? current[0].slice(1, current[0].indexOf(MARK, 1)).split(';').filter(part => part && !part.startsWith('ch='))
          : [];
        previous.push('ch=' + cont.join('\u200c'));
        cells[0] = mark(previous.join(';')) + stripMarks(cells[0]);
        out[headerIndex] = n.row(cells, true, out[headerIndex].grid);
      }
      if (groups) {
        const labels = groups[1].split(sep).map(cell => cell.trim());
        if (labels.length !== cols || labels[0] === '>' ||
            labels.some(cell => !cell || cell === '^' || cell.includes('|')))
          throw Error('Expected one group per column, with > to extend the previous group');
        const grid = out[1].grid;
        out[1] = {...out[1], grid:'labels'};
        out.splice(1, 0, n.row(labels, true, grid));
      }
      if (continued) {
        const headerIndex = out.findIndex(row => row.type === 'thead' && row.grid !== 'labels');
        out[headerIndex] = {...out[headerIndex], continued:continued[1].trim()};
      }
      for (const [index, id] of bodyNotes.entries())
        out.push(n.text('Note ' + (index + 1) + '. ' + notes.get(id)));
      return out;
    }
  },
  listoftables: {
    parse({locale}, n) {
      if (!listed.length) throw Error('No tables to list');
      const title = locale === 'zh-CN' ? '表格目录' : 'List of Tables';
      return [n.heading(title), ...listed.map(item =>
        n.text(item.reference + (item.title ? '. ' + item.title : '')))];
    }
  }
};
