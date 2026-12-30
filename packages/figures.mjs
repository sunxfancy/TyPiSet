import {heading} from './i18n.mjs';

const numbering = {label:'Figure', counter:'figure'};
const figures = [];

function fields(line) {
  const values = line.split('|').map(s => s.trim());
  if (!values[0] || /[\x00-\x1f]/.test(values[0]))
    throw Error('Expected a relative image path');
  return values;
}

function takeOptions(title) {
  const match = /^\[([^\]]*)\](?:\s+|$)/.exec(title);
  if (!match) {
    if (title.startsWith('[')) throw Error('Malformed figure options');
    return {title, options:[]};
  }
  const options = match[1].trim() ? match[1].trim().split(/\s+/) : [];
  return {title: title.slice(match[0].length), options};
}

function settings(options) {
  const seen = new Set();
  let width = 100, crop = null, top = false, rotate = 0;
  let height = '', scale = 0, angle = 0, origin = 'c';
  let draft = false, alt = '', page = 1, format = 'a', subcaption = true;
  let sawWidth = false;
  for (const option of options) {
    if (option === 'draft' || option === 'keepaspectratio' || option === 'nosubcaption') {
      if (seen.has(option)) throw Error('Duplicate figure option ' + option);
      seen.add(option);
      if (option === 'draft') draft = true;
      if (option === 'nosubcaption') subcaption = false;
      continue;
    }
    const match = /^(width|height|totalheight|scale|crop|caption|rotate|angle|origin|alt|page|format|align)\s*=\s*(.+)$/.exec(option);
    if (!match) throw Error('Invalid figure option ' + option);
    const [,key,value] = match;
    if (seen.has(key)) throw Error('Duplicate figure option ' + key);
    seen.add(key);
    if (key === 'width') {
      if (!/^(?:[1-9]\d?|100)%$/.test(value))
        throw Error('Expected width from 1% to 100%');
      width = Number(value.slice(0,-1));
      sawWidth = true;
    } else if (key === 'height' || key === 'totalheight') {
      if (!/^(?:[1-9]\d?|100)%$/.test(value) && !/^[1-9]\d{0,3}pt$/.test(value))
        throw Error('Expected ' + key + ' as 1% to 100% or 1pt to 9999pt');
      height = value;
    } else if (key === 'scale') {
      if (!/^(?:0\.\d{1,3}|1(?:\.0{1,3})?)$/.test(value))
        throw Error('Expected scale from 0.001 to 1');
      scale = Number(value);
    } else if (key === 'rotate' || key === 'angle') {
      if (!/^-?(?:0|[1-9]\d{0,2}|360)$/.test(value))
        throw Error('Expected angle from -360 to 360');
      angle = Number(value);
    } else if (key === 'origin') {
      if (!/^(?:c|l|r|t|b|lt|lb|rt|rb|tl|bl|tr|br)$/.test(value))
        throw Error('Expected a rotation origin');
      origin = value;
    } else if (key === 'crop') {
      const parts = value.split(',').map(s => s.trim());
      if (parts.length !== 4 || parts.some(s => !/^\d+$/.test(s) || Number(s) > 8192))
        throw Error('Expected crop=x,y,width,height in source pixels');
      crop = parts.map(Number);
      if (!crop[2] || !crop[3]) throw Error('Crop dimensions must be positive');
    } else if (key === 'alt') {
      if (!value || value.length > 200 || /[\x00-\x1f|#]/.test(value))
        throw Error('Expected plain alternative text');
      alt = value;
    } else if (key === 'page') {
      if (!/^[1-9]\d{0,2}$/.test(value)) throw Error('Expected PDF page from 1 to 999');
      page = Number(value);
    } else if (key === 'format') {
      if (!/^[aA1]$/.test(value)) throw Error('Expected format=a, A or 1');
      format = value;
    } else if (key === 'align') {
      if (!['left','center','right','justified'].includes(value))
        throw Error('Expected align=left, center, right or justified');
    } else if (value !== 'top' && value !== 'bottom') {
      throw Error('Expected caption=top or caption=bottom');
    } else {
      top = value === 'top';
    }
  }
  if (scale && !sawWidth) width = Math.max(1, Math.min(100, Math.round(scale * 100)));
  if (!sawWidth && !scale && height.endsWith('%')) width = Number(height.slice(0, -1));
  const turn = ((angle % 360) + 360) % 360;
  const ortho = turn % 90 === 0;
  const fragment = [];
  if (draft) fragment.push('draft=1');
  if (page !== 1) fragment.push('page=' + page);
  if (!ortho || origin !== 'c') {
    fragment.push('angle=' + angle);
    fragment.push('origin=' + origin);
    if (crop) {
      fragment.push('crop=' + crop.join(','));
      crop = null;
    }
    rotate = 0;
  } else if (turn === 90) rotate = 90;
  else if (turn === 180) rotate = 180;
  else if (turn === 270) rotate = angle < 0 ? -90 : 270;
  else rotate = 0;
  return {width, crop, top, rotate, fragment, alt, format, subcaption};
}

function withPath(path, spec) {
  return spec.fragment.length ? path + '#' + spec.fragment.join(';') : path;
}

function captionText(locale, reference, title, spec) {
  let text = heading(locale, reference, title);
  if (spec.alt) text += ' [' + spec.alt + ']';
  return text;
}

function panelLabel(format, index) {
  if (format === '1') return String(index + 1);
  return String.fromCharCode((format === 'A' ? 65 : 97) + index);
}

const figure = {
  ...numbering,
  parse({title, body, reference, locale, anchor}, node) {
    const parsed = takeOptions(title);
    const line = body.trim();
    if (line.includes('\n')) throw Error('Expected one image line');
    const [path, ...options] = fields(line);
    const spec = settings([...parsed.options, ...options]);
    figures.push({reference, title: parsed.title, anchor});
    return [node.image(withPath(path, spec), captionText(locale, reference, parsed.title, spec), spec)];
  }
};

const panels = {
  ...numbering,
  parse({title, body, reference, anchor, locale}, node) {
    const parsed = takeOptions(title);
    const rows = body.trim().split(/\n+/);
    const count = rows.length;
    if (count < 2 || count > 4) throw Error('Expected two to four panels');
    const ids = new Set([anchor]);
    const groupSpec = settings(parsed.options);
    const group = heading(locale, reference, parsed.title);
    figures.push({reference, title: parsed.title, anchor});
    return [node.heading(group), ...rows.map((row, index) => {
      const [path, info, ...extra] = fields(row);
      const match = /^#([\w:.-]{1,96})(?:\s+(.+))?$/.exec(info || '');
      if (!match)
        throw Error('Expected path | #id Subcaption in panel ' + (index+1));
      const [,id,text] = match;
      if (ids.has(id)) throw Error('Duplicate anchor ' + id);
      ids.add(id);
      const spec = settings([...parsed.options.filter(option => !extra.some(item => item.split('=')[0] === option.split('=')[0])), ...extra]);
      const suffix = 'abcd'[index];
      const shown = text && spec.subcaption ? text : '';
      const caption = shown
        ? '(' + panelLabel(spec.format || groupSpec.format, index) + ') ' + shown
        : '(' + panelLabel(spec.format || groupSpec.format, index) + ')';
      return node.panel(withPath(path, spec), caption, {
        ...spec, id, reference: reference + suffix, index, count, caption: group
      });
    })];
  }
};

const subfloat = {
  ...numbering,
  parse({title, body, reference, anchor, locale}, node) {
    const parsed = takeOptions(title);
    const line = body.trim();
    if (!line || line.includes('\n')) throw Error('Expected one image line');
    const [path, info, ...extra] = fields(line);
    const match = info ? /^#([\w:.-]{1,96})(?:\s+(.+))?$/.exec(info) : null;
    if (info && !match) throw Error('Expected path | #id Subcaption');
    const spec = settings([...parsed.options, ...extra]);
    const shown = match?.[2] || parsed.title;
    figures.push({reference, title: parsed.title, anchor: match?.[1] || anchor});
    const image = node.image(withPath(path, spec),
      shown ? '(a) ' + shown : reference, spec);
    if (match?.[1]) {
      image.id = match[1];
      image.reference = reference + 'a';
    }
    return [node.heading(heading(locale, reference, parsed.title)), image];
  }
};

const listoffigures = {
  parse({locale}, node) {
    if (!figures.length) throw Error('No figures to list');
    const title = locale === 'zh-CN' ? '插图目录' : 'List of Figures';
    return [node.heading(title), ...figures.map(item =>
      node.text(item.reference + (item.title ? '. ' + item.title : '')))];
  }
};

export default {figure, panels, subfloat, listoffigures};
