import {heading} from './i18n.mjs';

const numbering = {label:'Figure', counter:'figure'};

function fields(line) {
  const values = line.split('|').map(s => s.trim());
  if (!values[0] || /[\x00-\x1f]/.test(values[0]))
    throw Error('Expected a relative image path');
  return values;
}

function settings(options) {
  const seen = new Set();
  let width = 100, crop = null, top = false, rotate = 0;
  for (const option of options) {
    const match = /^(width|crop|caption|rotate)\s*=\s*(.+)$/.exec(option);
    if (!match) throw Error('Invalid figure option ' + option);
    const [,key,value] = match;
    if (seen.has(key)) throw Error('Duplicate figure option ' + key);
    seen.add(key);
    if (key === 'width') {
      if (!/^(?:[1-9]\d?|100)%$/.test(value))
        throw Error('Expected width from 1% to 100%');
      width = Number(value.slice(0,-1));
    } else if (key === 'rotate') {
      if (!/^(?:0|-?(?:90|180|270))$/.test(value))
        throw Error('Expected rotate=0, 90, 180 or 270 with optional minus sign');
      rotate = Number(value);
    } else if (key === 'crop') {
      const parts = value.split(',').map(s => s.trim());
      if (parts.length !== 4 || parts.some(s => !/^\d+$/.test(s) || Number(s) > 8192))
        throw Error('Expected crop=x,y,width,height in source pixels');
      crop = parts.map(Number);
      if (!crop[2] || !crop[3]) throw Error('Crop dimensions must be positive');
    } else {
      if (value !== 'top' && value !== 'bottom')
        throw Error('Expected caption=top or caption=bottom');
      top = value === 'top';
    }
  }
  return {width,crop,top,rotate};
}

const figure = {
  ...numbering,
  parse({title, body, reference, locale}, node) {
    const line = body.trim();
    if (line.includes('\n')) throw Error('Expected one image line');
    const [path, ...options] = fields(line);
    const {width,crop,top,rotate}=settings(options);
    return [node.image(path, heading(locale, reference, title), {width,crop,top,rotate})];
  }
};

const panels = {
  ...numbering,
  parse({title, body, reference, anchor, locale}, node) {
    const rows = body.trim().split(/\n+/);
    const count = rows.length;
    if (count < 2 || count > 12) throw Error('Expected two to twelve panels');
    const ids = new Set([anchor]);
    const group = heading(locale, reference, title);
    return [node.heading(group), ...rows.map((row,index) => {
      const [path, info, ...extra] = fields(row);
      const match = /^#([\w:.-]{1,96})\s+(.+)$/.exec(info || '');
      if (!match)
        throw Error('Expected path | #id Subcaption in panel ' + (index+1));
      const [,id,text] = match;
      if (ids.has(id)) throw Error('Duplicate anchor ' + id);
      ids.add(id);
      const suffix = 'abcdefghijkl'[index];
      return node.panel(path, '(' + suffix + ') ' + text, {
        ...settings(extra), id, reference:reference + suffix, index, count, caption:group
      });
    })];
  }
};

export default {figure, panels};
