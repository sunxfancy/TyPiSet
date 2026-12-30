import {heading} from './i18n.mjs';

// Select physical source lines before expanding tabs or wrapping for a target.
function excerpt(title, length) {
  const options = title.match(/^\[((?:lines|start|highlight)=[^\]]*)\](?:\s+|$)/);
  if (!options) {
    if (/^\[(lines|start|highlight)=/.test(title)) throw Error('Malformed listing options');
    return {title, first:1, last:length, start:1};
  }
  let first = 1, last = length, start = 1;
  let highlights;
  const seen = new Set();
  for (const field of options[1].trim().split(/\s+/)) {
    if (field.startsWith('highlight=')) {
      if (highlights) throw Error('Duplicate listing highlight');
      highlights = field.slice(10).split(',').map(range => {
        const m = /^([1-9]\d{0,7})(?:-([1-9]\d{0,7}))?$/.exec(range);
        if (!m) throw Error('Invalid highlighted line range');
        return [Number(m[1]), Number(m[2] || m[1])];
      });
      continue;
    }
    const match = /^(lines|start|highlight)=([1-9]\d{0,6})(?:-([1-9]\d{0,6}))?$/.exec(field);
    if (!match || seen.has(match[1])) throw Error('Invalid listing option ' + field);
    seen.add(match[1]);
    if (match[1] === 'start') {
      if (match[3]) throw Error('Expected a single starting line');
      start = Number(match[2]);
    } else {
      first = Number(match[2]);
      last = Number(match[3] || match[2]);
    }
  }
  if (last < first || last > length) throw Error('Listing range outside source');
  // Mark each displayed line at most once, even for unsorted input ranges.
  const marked = new Set();
  for (const [lo, hi] of highlights || []) {
    if (lo < start + first - 1 || hi > start + last - 1 || hi < lo)
      throw Error('Highlighted line outside listing excerpt');
    for (let i = lo; i <= hi; ++i) {
      if (marked.has(i)) throw Error('Overlapping highlighted lines');
      marked.add(i);
    }
  }
  return {title:title.slice(options[0].length), first, last, start, marked};
}

export default {
  code:{
    label:'Listing',counter:'listing',document:true,
    parse({anchor,title,body,reference,locale},n){
      if(!body.trim())throw Error('Expected source lines');
      const lines=body.replace(/\n$/,'').split('\n');
      const selection = excerpt(title, lines.length);
      title = selection.title;
      const {first, last, start} = selection;
      const width = String(start + last - 1).length;
      const out=[n.heading(heading(locale,reference,title))];
      for (let i = first - 1; i < last; ++i) {
        const line = lines[i], number = start + i;
        const expanded=line.replaceAll('\t','    ');
        const row = n.code(String(number).padStart(width)+'  '+expanded);
        if (selection.marked?.has(number)) row.highlight = true;
        if (anchor) {
          const id = anchor + ':' + number;
          if (id.length > 96) throw Error('Listing anchor too long for line references');
          const reference = locale === 'zh-CN' ? '\u7b2c' + number + '\u884c' : 'line ' + number;
          out.push({...row, id, reference});
        } else {
          out.push(row);
        }
      }
      return out;
    }
  }
};
