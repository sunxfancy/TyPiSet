import {heading} from './i18n.mjs';

const numbering = {label:'Figure', counter:'figure'};
const figures = [];
const captionSetup = {
  align: '', style: '', margin: '', font: '', labelfont: '', labelsep: 'colon',
  position: '', skip: '', name: ''
};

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

function lengthValue(value, key) {
  if (/^(?:[1-9]\d?|100)%$/.test(value) || /^[1-9]\d{0,3}(?:\.\d+)?(?:pt|bp|mm|cm|in)$/.test(value) ||
      /^[1-9]\d{0,3}pt$/.test(value))
    return value.endsWith('%') || /[a-z]/.test(value) ? value : value + 'pt';
  throw Error('Expected ' + key + ' as a percentage or a length');
}

function settings(options) {
  const seen = new Set();
  let autoCrop = false;
  let width = 100, crop = null, top = captionSetup.position === 'top', rotate = 0;
  let height = '', totalheight = '', scale = 0, angle = 0, origin = 'c';
  let draft = false, alt = '', page = 1, format = 'a', subcaption = true;
  let sawWidth = false, keepaspect = false, clip = true, widthAbs = '';
  let sawRotate = false, sawAngle = false;
  let trim = null, viewport = null, align = captionSetup.align, style = captionSetup.style;
  let subtop = null, columns = 0, margin = captionSetup.margin;
  let capfont = captionSetup.font, caplabel = captionSetup.labelfont;
  for (const option of options) {
    if (option === 'draft' || option === 'keepaspectratio' || option === 'nosubcaption' ||
        option === 'clip' || option === 'noclip') {
      if (seen.has(option === 'noclip' ? 'clip' : option)) throw Error('Duplicate figure option ' + option);
      seen.add(option === 'noclip' ? 'clip' : option);
      if (option === 'draft') draft = true;
      if (option === 'keepaspectratio') keepaspect = true;
      if (option === 'nosubcaption') subcaption = false;
      if (option === 'clip') clip = true;
      if (option === 'noclip') clip = false;
      continue;
    }
    const match = /^(width|height|totalheight|scale|crop|caption|rotate|angle|origin|alt|actualtext|page|format|align|trim|viewport|type|style|margin|font|labelfont|labelsep|subcaptions|columns|position)\s*=\s*(.+)$/.exec(option);
    if (!match) throw Error('Invalid figure option ' + option);
    const [,key,value] = match;
    if (seen.has(key)) throw Error('Duplicate figure option ' + key);
    seen.add(key);
    if (key === 'width') {
      if (/^(?:[1-9]\d?|100)%$/.test(value)) {
        width = Number(value.slice(0,-1));
        sawWidth = true;
      } else {
        widthAbs = lengthValue(value, 'width');
        sawWidth = true;
      }
    } else if (key === 'height') {
      height = lengthValue(value, 'height');
    } else if (key === 'totalheight') {
      totalheight = lengthValue(value, 'totalheight');
    } else if (key === 'scale') {
      if (!/^(?:0\.\d{1,3}|1(?:\.0{1,3})?)$/.test(value))
        throw Error('Expected scale from 0.001 to 1');
      scale = Number(value);
    } else if (key === 'rotate') {
      if (!/^-?(?:0|90|180|270)$/.test(value))
        throw Error('Expected rotate=0, 90, 180 or 270');
      angle = Number(value);
      sawRotate = true;
    } else if (key === 'angle') {
      if (!/^-?(?:0|[1-9]\d{0,2}|360)$/.test(value))
        throw Error('Expected angle from -360 to 360');
      angle = Number(value);
      sawAngle = true;
    } else if (key === 'origin') {
      const named = {c:'c', center:'c', l:'l', left:'l', r:'r', right:'r', t:'t', top:'t', b:'b', bottom:'b',
        lt:'lt', lb:'lb', rt:'rt', rb:'rb', tl:'tl', bl:'bl', tr:'tr', br:'br'};
      if (!named[value]) throw Error('Expected a rotation origin');
      origin = named[value];
    } else if (key === 'crop' && value === 'auto') {
      autoCrop = true;
    } else if (key === 'crop') {
      const parts = value.split(',').map(s => s.trim());
      if (parts.length !== 4 || parts.some(s => !/^\d+$/.test(s) || Number(s) > 8192))
        throw Error('Expected crop=x,y,width,height in source pixels');
      crop = parts.map(Number);
      if (!crop[2] || !crop[3]) throw Error('Crop dimensions must be positive');
    } else if (key === 'trim') {
      const parts = value.split(',').map(s => s.trim());
      if (parts.length !== 4 || parts.some(s => !/^\d+(?:\.\d+)?$/.test(s)))
        throw Error('Expected trim=left,bottom,right,top');
      trim = parts.map(Number);
    } else if (key === 'viewport') {
      const parts = value.split(',').map(s => s.trim());
      if (parts.length !== 4 || parts.some(s => !/^-?\d+(?:\.\d+)?$/.test(s)))
        throw Error('Expected viewport=llx,lly,urx,ury');
      viewport = parts.map(Number);
    } else if (key === 'alt' || key === 'actualtext') {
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
      if (!['left','center','right','justified','justify'].includes(value))
        throw Error('Expected align=left, center, right or justified');
      align = value === 'justify' ? 'justified' : value;
    } else if (key === 'caption' || key === 'position') {
      if (value !== 'top' && value !== 'bottom')
        throw Error('Expected caption=top or caption=bottom');
      top = value === 'top';
    } else if (key === 'style') {
      if (!['plain','base','default','ruled','hang'].includes(value))
        throw Error('Expected a named caption style');
      style = value;
    } else if (key === 'margin') {
      if (!/^[0-9]\d{0,2}(?:pt)?$/.test(value)) throw Error('Expected caption margin');
      margin = value.replace(/pt$/, '');
    } else if (key === 'subcaptions') {
      if (value !== 'top' && value !== 'bottom') throw Error('Expected subcaptions=top or bottom');
      subtop = value === 'top';
    } else if (key === 'columns') {
      if (!/^[1-4]$/.test(value)) throw Error('Expected columns from 1 to 4');
      columns = Number(value);
    } else if (key === 'font') {
      capfont = value;
    } else if (key === 'labelfont') {
      caplabel = value;
    } else if (key === 'labelsep' || key === 'type') {
      // Caption text only.
    }
  }
  if (!sawWidth && !scale && height.endsWith('%') && !widthAbs) width = Number(height.slice(0, -1));
  const turn = ((angle % 360) + 360) % 360;
  const fragment = [];
  if (autoCrop) fragment.push('crop=auto');
  if (draft) fragment.push('draft=1');
  if (page !== 1) fragment.push('page=' + page);
  if (height) fragment.push('height=' + height);
  if (totalheight) fragment.push('totalheight=' + totalheight);
  if (scale) fragment.push('scale=' + scale);
  if (widthAbs) fragment.push('widthpt=' + widthAbs);
  if (keepaspect) fragment.push('keepaspectratio=1');
  if (align) fragment.push('capalign=' + align);
  if (style) fragment.push('capstyle=' + style);
  if (margin) fragment.push('capmargin=' + margin);
  if (capfont) fragment.push('capfont=' + capfont);
  if (caplabel) fragment.push('caplabelfont=' + caplabel);
  if (trim) fragment.push('trim=' + trim.join(','));
  if (viewport) fragment.push('viewport=' + viewport.join(','));
  if (!clip) fragment.push('clip=0');
  const ortho = turn % 90 === 0;
  // rotate= stays on the orthogonal right-angle path. Arbitrary angles use angle=.
  if ((!ortho && (sawAngle || turn !== 0)) || origin !== 'c') {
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
  if (sawRotate && sawAngle) throw Error('Use either rotate= or angle=, not both');
  const panelTop = subtop === null ? top : subtop;
  return {width, crop, top: panelTop, rotate, fragment, alt, format, subcaption, columns, groupTop: top};
}

function withPath(path, spec) {
  return spec.fragment.length ? path + '#' + spec.fragment.join(';') : path;
}

function captionText(locale, reference, title, spec) {
  let label = reference;
  if (captionSetup.labelsep === 'space') label = reference;
  let text = heading(locale, label, title);
  if (captionSetup.labelsep === 'none') text = title || reference;
  if (captionSetup.labelsep === 'period' && title) text = reference + '. ' + title;
  if (captionSetup.name) text = captionSetup.name + (text.startsWith(reference) ? text.slice(reference.length) : ' ' + text);
  if (spec.alt) text += ' [' + spec.alt + ']';
  if (spec.fragment.includes('draft=1')) text += ' [draft]';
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
    if (count < 2 || count > 12) throw Error('Expected two to twelve panels');
    const ids = new Set([anchor]);
    const groupSpec = settings(parsed.options);
    const group = heading(locale, reference, parsed.title);
    figures.push({reference, title: parsed.title, anchor});
    const nodes = [node.heading(group)];
    rows.forEach((row, index) => {
      const [path, info, ...extra] = fields(row);
      const match = /^#([\w:.-]{1,96})(?:\s+(.+))?$/.exec(info || '');
      if (!match)
        throw Error('Expected path | #id Subcaption in panel ' + (index+1));
      const [,id,text] = match;
      if (ids.has(id)) throw Error('Duplicate anchor ' + id);
      ids.add(id);
      const spec = settings([...parsed.options.filter(option => !extra.some(item => item.split('=')[0] === option.split('=')[0])), ...extra]);
      const suffix = panelLabel(spec.format || groupSpec.format, index);
      const shown = text && spec.subcaption ? text : '';
      const caption = spec.subcaption
        ? (shown ? '(' + suffix + ') ' + shown : '(' + suffix + ')')
        : '\u200b';
      nodes.push(node.panel(withPath(path, spec), caption, {
        ...spec, id, reference: reference + panelLabel('a', index), index, count, caption: group
      }));
    });
    return nodes;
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
    const caption = spec.subcaption === false ? (shown || ' ')
      : (shown ? '(' + panelLabel(spec.format, 0) + ') ' + shown : '(' + panelLabel(spec.format, 0) + ')');
    const image = node.image(withPath(path, spec), caption, spec);
    if (match?.[1]) {
      image.id = match[1];
      image.reference = reference + 'a';
    }
    return [node.heading(heading(locale, reference, parsed.title)), image];
  }
};

const captionof = {
  label: 'Figure', counter: 'figure',
  parse({title, reference, locale}, node) {
    const parsed = takeOptions(title);
    const kind = /^(figure|table|listing|algorithm)\b/i.exec(parsed.title);
    if (!kind) throw Error('Expected captionof figure, table, listing or algorithm');
    const text = parsed.title.slice(kind[0].length).trim();
    const label = kind[1].toLowerCase() === 'figure' ? reference : (kind[1][0].toUpperCase() + kind[1].slice(1).toLowerCase());
    figures.push({reference: label, title: text, anchor: ''});
    return [node.text(heading(locale, label, text || 'Caption outside a float'))];
  }
};

const captionsetup = {
  silent: true,
  parse({title}) {
    const parsed = takeOptions(title.startsWith('[') ? title : '[' + title.replaceAll(' ', '') + ']');
    for (const option of parsed.options) {
      const [key, value] = option.split('=');
      if (key === 'justification' || key === 'align') captionSetup.align = value === 'justified' || value === 'justify' ? 'justified' : value;
      else if (key === 'style') captionSetup.style = value;
      else if (key === 'margin') captionSetup.margin = String(value).replace(/pt$/, '');
      else if (key === 'position') captionSetup.position = value;
      else if (key === 'labelsep') captionSetup.labelsep = value;
      else if (key === 'font' || key === 'labelfont') captionSetup[key] = value;
      else if (key === 'name' || key === 'figurename' || key === 'tablename') captionSetup.name = value;
      else if (key === 'skip') captionSetup.skip = value;
      else throw Error('Unknown caption setup ' + key);
    }
    return [];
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

export default {figure, panels, subfloat, listoffigures, captionof, captionsetup};
