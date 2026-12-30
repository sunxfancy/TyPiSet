import {heading} from './i18n.mjs';

// Dimensions: length, mass, time, current, temperature, amount, luminous intensity.
const units = {
  m:[1,1], g:[1e-3,0,1], s:[1,0,0,1], A:[1,0,0,0,1],
  K:[1,0,0,0,0,1], mol:[1,0,0,0,0,0,1], cd:[1,0,0,0,0,0,0,1],
  L:[1e-3,3], l:[1e-3,3], min:[60,0,0,1], h:[3600,0,0,1], d:[86400,0,0,1],
  Hz:[1,0,0,-1], N:[1,1,1,-2], Pa:[1,-1,1,-2],
  J:[1,2,1,-2], W:[1,2,1,-3], C:[1,0,0,1,1], V:[1,2,1,-3,-1],
  ohm:[-1,2,1,-3,-2], S:[1,-2,-1,3,2], F:[-1,-2,1,4,2],
  Wb:[1,2,1,-2,-1], T:[1,0,1,-2,-1], H:[1,2,1,-2,-2],
  lm:[1,0,0,0,0,0,0,1], lx:[1,-2,0,0,0,0,0,1],
  Bq:[1,0,0,-1], Gy:[1,2,0,-2], Sv:[1,2,0,-2], kat:[1,0,0,-1,0,0,1],
  eV:[1.602176634e-19,2,1,-2], u:[1.66053906660e-27,0,1],
  bar:[1e5,-1,1,-2], angstrom:[1e-10,1], t:[1e3,0,1],
  rad:[1], sr:[1], deg:[1], arcmin:[1], arcsec:[1],
  percent:[0.01], ha:[1e4,2], Da:[1.66053906660e-27,0,1]
};
const prefixes = {
  Q:1e30, R:1e27, Y:1e24, Z:1e21, E:1e18, P:1e15, T:1e12, G:1e9, M:1e6, k:1e3,
  h:1e2, da:1e1, d:1e-1, c:1e-2, m:1e-3, u:1e-6, n:1e-9, p:1e-12, f:1e-15, a:1e-18
};
const macros = {
  metre:'m', meter:'m', kilogram:'kg', gram:'g', second:'s', ampere:'A',
  kelvin:'K', mole:'mol', candela:'cd', litre:'L', liter:'L', minute:'min',
  hour:'h', day:'d', hertz:'Hz', newton:'N', pascal:'Pa', joule:'J', watt:'W',
  coulomb:'C', volt:'V', ohm:'ohm', siemens:'S', farad:'F', weber:'Wb',
  tesla:'T', henry:'H', lumen:'lm', lux:'lx', becquerel:'Bq', gray:'Gy',
  sievert:'Sv', katal:'kat', radian:'rad', degree:'deg', percent:'percent',
  tonne:'t', hectare:'ha', dalton:'Da', electronvolt:'eV', steradian:'sr',
  arcminute:'arcmin', arcsecond:'arcsec', celsius:'degC',
  kg:'kg', g:'g', mg:'mg', ug:'ug', m:'m', km:'km', cm:'cm', mm:'mm', um:'um',
  s:'s', ms:'ms', us:'us', ns:'ns', A:'A', mA:'mA', uA:'uA', mol:'mol',
  mmol:'mmol', Hz:'Hz', kHz:'kHz', MHz:'MHz', N:'N', Pa:'Pa', kPa:'kPa',
  J:'J', kJ:'kJ', W:'W', kW:'kW', V:'V', mV:'mV', F:'F', H:'H', T:'T',
  L:'L', mL:'mL', uL:'uL', kohm:'kohm', Mohm:'Mohm'
};
const prefixMacros = {
  quetta:'Q', ronna:'R', yotta:'Y', zetta:'Z', exa:'E', peta:'P', tera:'T',
  giga:'G', mega:'M', kilo:'k', hecto:'h', deca:'da', deka:'da', deci:'d',
  centi:'c', milli:'m', micro:'u', nano:'n', pico:'p', femto:'f', atto:'a'
};
const custom = new Map();
const print = {
  locale: 'en',
  decimal: '.',
  product: '\\,',
  explicitPlus: true,
  retainMantissa: true,
  retainZeroExponent: true,
  tight: false,
  group: false,
  perMode: 'slash'
};

function expandMacros(input) {
  let text = input.trim();
  text = text.replace(/\\tothe\s*\{(-?\d+(?:\.\d+)?)\}/g, '^$1');
  text = text.replace(/\\raiseto\s*\{(-?\d+(?:\.\d+)?)\}/g, '^$1');
  text = text.replace(/\\squared\b/g, '^2').replace(/\\cubed\b/g, '^3');
  text = text.replace(/\\square\s*\\([A-Za-z]+)/g, '\\$1^2');
  text = text.replace(/\\cubic\s*\\([A-Za-z]+)/g, '\\$1^3');
  text = text.replace(/\\per\b/g, '/');
  text = text.replace(/\\([A-Za-z]+)/g, (_, name) => {
    if (prefixMacros[name]) return prefixMacros[name];
    if (macros[name]) return macros[name];
    if (custom.has(name)) return custom.get(name).symbol;
    throw Error('Unknown unit macro '+name);
  });
  return text.replace(/\s*\/\s*/g, '/').replace(/([A-Za-z])\s+(?=[A-Za-z\\])/g, '$1.');
}

function unit(input) {
  const dims = Array(7).fill(0);
  let scale=1, sign=1;
  if (input.length>160) throw Error('Unit expression too long');
  const expanded = expandMacros(input);
  const tex = expanded.replace(/\s*([*/])\s*/g,'$1').replace(/\s+/g,'*').replace(/\./g,'*').split(/([*/])/).map(token=>{
    if (token==='/' || token==='*') {
      sign=token==='/'?-1:1;
      if (token === '/') return print.perMode === 'power' ? (print.tight ? '\\!' : print.product) : '/';
      return print.tight ? '\\!' : print.product;
    }
    if (token === 'percent' || token === '%') {
      scale *= (0.01)**sign;
      sign = 1;
      return '\\%';
    }
    const m=/^([a-zA-Z]+)(?:\^?(-?[0-9]+(?:\.\d+)?))?$/.exec(token);
    if (!m) throw Error('Invalid unit factor '+token);
    let name=m[1], prefix=1, prefixName='';
    if (custom.has(name)) {
      const item = custom.get(name);
      const power=Number(m[2]||1);
      scale *= (item.scale)**(power*sign);
      item.dims.forEach((p,i)=>dims[i]+=p*power*sign);
      sign=1;
      return item.tex+(power===1?'':'^{'+power+'}');
    }
    if (name === 'degC') {
      scale *= 1;
      dims[5] += sign;
      sign = 1;
      return '^{\\circ}\\mathrm{C}';
    }
    if (name === 'angstrom') {
      const power = Number(m[2] || 1);
      const [factor, ...powers] = units.angstrom;
      scale *= (factor * prefix) ** (power * sign);
      powers.forEach((p, i) => { if (i < 7) dims[i] += p * power * sign; });
      const reciprocal = sign < 0 && print.perMode === 'power';
      sign = 1;
      const shown = reciprocal ? -power : power;
      return '\\mathrm{\\AA}' + (shown === 1 ? '' : '^{' + shown + '}');
    }
    if (!Object.hasOwn(units,name)) {
      if (name.startsWith('da') && Object.hasOwn(units, name.slice(2))) {
        prefix=prefixes.da; prefixName='da'; name=name.slice(2);
      } else if (Object.hasOwn(prefixes,name[0])) {
        prefix=prefixes[name[0]]; prefixName=name[0]; name=name.slice(1);
        if (['min','h','d'].includes(name) && prefixName) throw Error('Unexpected prefix on '+name);
      }
    }
    if (!Object.hasOwn(units,name)) throw Error('Unknown unit '+m[1]);
    const [factor,...powers]=units[name], power=Number(m[2]||1);
    scale *= (factor*prefix)**(power*sign);
    powers.forEach((p,i)=>{ if (i < 7) dims[i]+=p*power*sign; });
    const reciprocal = sign < 0 && print.perMode === 'power';
    sign=1;
    const symbol=prefixName==='u'?'\\mu\\mathrm{'+name+'}':'\\mathrm{'+(prefixName+name)+'}';
    const shown = reciprocal ? -power : power;
    return symbol+(shown===1?'':'^{'+shown+'}');
  }).join('');
  if (!Number.isFinite(scale)||!scale) throw Error('Unit scale out of range');
  return {dims,scale,tex};
}

function groupDigits(text) {
  if (!print.group) return text;
  return text.replace(/-?\d{4,}/g, value => value.replace(/\B(?=(\d{3})+(?!\d))/g, '\\,'));
}

function localize(text) {
  const grouped = groupDigits(text);
  if (print.decimal === '.') return grouped;
  return grouped.replace(/(\d)\.(\d)/g, '$1' + print.decimal + '$2');
}

function splitList(text) {
  if (text.includes(';')) return [text];
  if (!/,/.test(text) && !/\s+and\s+/i.test(text)) return [text];
  const parts = [];
  let rest = text.trim();
  while (rest) {
    const and = /\s+and\s+/i.exec(rest);
    const comma = rest.indexOf(',');
    if (comma >= 0 && (and === null || comma < and.index)) {
      parts.push(rest.slice(0, comma).trim());
      rest = rest.slice(comma + 1).trim();
    } else if (and) {
      parts.push(rest.slice(0, and.index).trim());
      rest = rest.slice(and.index + and[0].length).trim();
    } else {
      parts.push(rest);
      break;
    }
  }
  return parts.filter(Boolean);
}

function normalizeNumber(source) {
  let text = source.trim().replace(/~/g, '').replace(/\\,/g, '');
  text = text.replace(/(\d),(\d)/g, '$1.$2');
  text = text.replace(/[dD](?=[+-]?\d)/g, 'e');
  if (/^[+-]?e[+-]?\d+$/i.test(text)) text = text.replace(/^([+-]?)e/i, '$11e');
  if (/^\.\d/.test(text)) text = '0' + text;
  if (/^[+-]\.\d/.test(text)) text = text.replace(/^([+-])\./, '$10.');
  return text;
}

function formatNumber(source) {
  const raw = source.trim();
  const text = normalizeNumber(raw);
  const match = /^([+-]?)(?:(\d+\.?\d*|\.\d+)|)(?:e([+-]?\d+))?$/i.exec(text);
  if (!match || (!match[2] && match[3] === undefined)) throw Error('Invalid number '+source);
  const mantissa = match[2] || '1';
  let sign = match[1] || '';
  if (print.explicitPlus && /^\+/.test(raw) && !sign) sign = '+';
  const body = localize(sign + mantissa);
  if (match[3] === undefined) return body;
  const exponent = Number(match[3]);
  if (exponent === 0 && !print.retainZeroExponent) return body;
  return body + '\\times10^{' + exponent + '}';
}

function numberToken(source) {
  const text = normalizeNumber(source);
  const match = /^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.exec(text);
  if (!match) throw Error('Invalid number '+source);
  return text;
}

function angleTex(source) {
  const dms = /^([+-]?\d+(?:[.,]\d+)?)(?:;(-?\d+(?:[.,]\d+)?))?(?:;(-?\d+(?:[.,]\d+)?))?$/.exec(source.trim());
  if (dms && source.includes(';')) {
    let tex = '';
    if (dms[1] !== undefined && dms[1] !== '') tex += localize(normalizeNumber(dms[1])) + '^{\\circ}';
    if (dms[2] !== undefined && dms[2] !== '') tex += localize(normalizeNumber(dms[2])) + "'";
    if (dms[3] !== undefined && dms[3] !== '') tex += localize(normalizeNumber(dms[3])) + "''";
    return tex || '0^{\\circ}';
  }
  const angle = /^([+-]?\d+(?:[.,]\d+)?)\s*(?:deg|degree|°)?\s*(?:(\d+(?:[.,]\d+)?)\s*(?:arcmin|')\s*)?(?:(\d+(?:[.,]\d+)?)\s*(?:arcsec|")\s*)?$/.exec(source.trim());
  if (!angle) return '';
  let tex = localize(normalizeNumber(angle[1])) + '^{\\circ}';
  if (angle[2]) tex += localize(normalizeNumber(angle[2])) + "'";
  if (angle[3]) tex += localize(normalizeNumber(angle[3])) + "''";
  return tex;
}

function durationTex(source) {
  const parts = source.trim().split(';');
  if (parts.length > 1) {
    const labels = ['\\mathrm{h}', '\\mathrm{min}', '\\mathrm{s}'];
    return parts.map((part, i) => part.trim() ? localize(normalizeNumber(part)) + '\\,' + labels[i] : '')
      .filter(Boolean).join('\\,');
  }
  const compound = /^([+-]?\d+(?:[.,]\d+)?)\s*h\s+([+-]?\d+(?:[.,]\d+)?)\s*min$/i.exec(source.trim());
  if (compound) {
    return localize(normalizeNumber(compound[1])) + '\\,\\mathrm{h}\\,' +
      localize(normalizeNumber(compound[2])) + '\\,\\mathrm{min}';
  }
  const named = /^([+-]?\d+(?:[.,]\d+)?)\s*(h|min|s|hour|minute|second)s?$/.exec(source.trim());
  if (named) {
    const unitName = {h:'h', hour:'h', min:'min', minute:'min', s:'s', second:'s'}[named[2]];
    return localize(normalizeNumber(named[1])) + '\\,\\mathrm{' + unitName + '}';
  }
  if (/^[+-]?\d+(?:[.,]\d+)?$/.test(source.trim()))
    return localize(normalizeNumber(source)) + '\\,\\mathrm{h}';
  return '';
}

// Keep mantissas as strings: trailing zeros specify the precision of a reading.
function measurement(source) {
  if (source.length > 256) throw Error('Measurement too long');
  const trimmed = source.trim().replace(/\u00b1/g, '+/-').replace(/\u2212/g, '-');
  if (trimmed.includes(';') && /^[+-]?\d/.test(trimmed) && !/[A-Za-z]/.test(trimmed.replace(/[eE]/g, ''))) {
    const dms = angleTex(trimmed);
    if (dms) return dms;
  }
  const angle = /^([+-]?\d+(?:[.,]\d+)?)\s*(?:deg|degree|°)\s*(?:(\d+(?:[.,]\d+)?)\s*(?:arcmin|')\s*)?(?:(\d+(?:[.,]\d+)?)\s*(?:arcsec|")\s*)?$/.exec(trimmed);
  if (angle) return angleTex(trimmed);
  const polar = /^([+-]?(?:\d+[.,]?\d*|[.,]\d+))\s*:\s*((?:\d+[.,]?\d*|[.,]\d+))(?:\s+([A-Za-z\\].*))?$/.exec(trimmed);
  if (polar) {
    const unitTex = polar[3] ? '\\,' + unit(polar[3]).tex : '';
    return localize(normalizeNumber(polar[1])) + '\\angle ' + localize(normalizeNumber(polar[2])) + unitTex;
  }
  const complex = /^([+-]?(?:\d+[.,]?\d*|[.,]\d+))\s*([+-])\s*((?:\d+[.,]?\d*|[.,]\d+))i(?:\s+([A-Za-z\\].*))?$/.exec(trimmed);
  if (complex) {
    const unitTex = complex[4] ? '\\,' + unit(complex[4]).tex : '';
    return '(' + localize(normalizeNumber(complex[1])) + complex[2] + localize(normalizeNumber(complex[3])) + '\\mathrm{i})' + unitTex;
  }
  const product = trimmed.split(/\s+x\s+/i);
  if (product.length > 1 && product.every(Boolean)) {
    const last = product.at(-1);
    const unitMatch = /^(.*\d)\s+([A-Za-z\\]\S*)$/.exec(last);
    const shared = unitMatch ? unitMatch[2] : '';
    return product.map((item, i) => {
      const piece = shared && i < product.length - 1 && !/[A-Za-z\\]$/.test(item) ? item + ' ' + shared : item;
      return measurement(piece);
    }).join('\\times ');
  }
  const range = /^(.+?)\s+(?:to|--|–)\s+(.+)$/.exec(trimmed);
  if (range) return measurement(range[1]) + '\\text{ to }' + measurement(range[2]);
  const list = splitList(trimmed);
  if (list.length > 1 && list.every(Boolean)) {
    const last = list.at(-1);
    const unitMatch = /^(.*\d)\s+([A-Za-z\\]\S*)$/.exec(last);
    const shared = unitMatch ? unitMatch[2] : '';
    const pieces = list.map((item, i) => {
      const piece = shared && i < list.length - 1 && !/[A-Za-z\\]$/.test(item) ? item + ' ' + shared : item;
      return measurement(piece);
    });
    const hadAnd = /\s+and\s+/i.test(trimmed);
    return pieces.join(pieces.length === 2 && hadAnd && !trimmed.includes(',')
      ? '\\text{ and }' : ',\\,');
  }

  const work = trimmed.replace(/(\d),(\d)/g, '$1.$2');
  const asymmetric = /^([+-]?(?:\d+\.?\d*|\.\d+))(?:[eEdD]([+-]?\d+))?\s*\+\s*((?:\d+\.?\d*|\.\d+))\s*[-−]\s*((?:\d+\.?\d*|\.\d+))\s+([A-Za-z\\].*)$/.exec(work);
  if (asymmetric) {
    const [, value, exponent, plus, minus, symbol] = asymmetric;
    const power = exponent === undefined ? '' : '\\times10^{' + Number(exponent) + '}';
    return '(' + localize(value) + power + '^{+' + localize(plus) + '}_{-' + localize(minus) + '})\\,' + unit(symbol).tex;
  }
  const described = /^([+-]?(?:\d+\.?\d*|\.\d+)(?:\((\d+)\))?)\s+([A-Za-z\\].*?)\s+\(([^)]{1,32})\)$/.exec(work);
  if (described && !/^(aq|l|s|g)$/.test(described[4])) {
    return measurement(described[1] + ' ' + described[3]) + '\\,\\mathrm{(' + described[4] + ')}';
  }

  const match = /^([+-]?(?:\d+\.?\d*|\.\d+))(?:\((\d+)\))?(?:\((\d+)\))?(?:[eEdD]([+-]?\d+))?(?:\s*\+\/-\s*((?:\d+\.?\d*|\.\d+))(?:[eEdD]([+-]?\d+))?)?\s*([A-Za-z\\]\S*)$/.exec(work);
  if (!match && /,|\s+and\s+/i.test(trimmed)) {
    const retry = splitList(trimmed);
    if (retry.length > 1) {
      const last = retry.at(-1);
      const unitMatch = /^(.*\d)\s+([A-Za-z\\]\S*)$/.exec(last);
      const shared = unitMatch ? unitMatch[2] : '';
      const pieces = retry.map((item, i) => {
        const piece = shared && i < retry.length - 1 && !/[A-Za-z\\]$/.test(item) ? item + ' ' + shared : item;
        return measurement(piece);
      });
      const hadAnd = /\s+and\s+/i.test(trimmed);
      return pieces.join(pieces.length === 2 && hadAnd && !trimmed.includes(',')
        ? '\\text{ and }' : ',\\,');
    }
  }
  if (!match) {
    const percentOnly = /^([+-]?(?:\d+\.?\d*|\.\d+))\s*%$/.exec(work);
    if (percentOnly) return localize(percentOnly[1]) + '\\,\\%';
    if (/^[+-]?(?:\d+\.?\d*|\.\d+)(?:[eEdD][+-]?\d+)?$/.test(work) || /^[+-]?[eEdD][+-]?\d+$/.test(work))
      return localize(normalizeNumber(work));
    throw Error('Expected value, optional uncertainty and unit: '+source);
  }
  const [,value,digits,second,exponent,uncertainty,errorExponent,symbol] = match;
  if ((digits || second) && uncertainty) throw Error('Specify only one uncertainty');
  if (second && !digits) throw Error('Specify the first uncertainty before the second');

  function power(exp) {
    if (exp === undefined) return '';
    if (String(exp).length > 5) throw Error('Exponent too long');
    return '\\times10^{'+Number(exp)+'}';
  }

  function place(digits) {
    const places = (value.split('.')[1] || '').length;
    const padded = digits.replace(/^0+(?=\d)/,'').padStart(places+1,'0');
    return places ? padded.slice(0,-places)+'.'+padded.slice(-places) : padded;
  }

  let tex = print.retainMantissa ? value : String(Number(value));
  if (digits) {
    tex += '\\pm '+place(digits);
    if (second) tex += '\\pm '+place(second);
    tex = '('+tex+')'+power(exponent);
  } else {
    tex += power(exponent);
    if (uncertainty) tex = '('+tex+'\\pm '+uncertainty+power(errorExponent)+')';
  }
  return localize(tex)+'\\,'+unit(symbol).tex;
}

function scolumn(spec, cell) {
  const m = /^(S|N)(?:\[(.*)\])?$/.exec(spec.trim());
  if (!m) throw Error('Expected an S column specification');
  const options = Object.fromEntries((m[2] || '').split(',').map(part => part.trim()).filter(Boolean).map(part => {
    const pair = /^([A-Za-z-]+)\s*=\s*(.+)$/.exec(part);
    if (!pair) throw Error('Invalid S option '+part);
    return [pair[1], pair[2]];
  }));
  let text = cell.trim();
  if (!text) return text;
  if (/^[+-]?(?:\d+[.,]?\d*|\.\d+)/.test(text)) {
    if (options['round-mode'] === 'places' && options['round-precision'] !== undefined) {
      const digits = Number(options['round-precision']);
      if (!Number.isInteger(digits) || digits < 0 || digits > 12) throw Error('Invalid round precision');
      text = Number(normalizeNumber(text)).toFixed(digits);
    } else if (options['round-mode'] === 'figures' && options['round-precision'] !== undefined) {
      const figures = Number(options['round-precision']);
      if (!Number.isInteger(figures) || figures < 1 || figures > 12) throw Error('Invalid figure count');
      const value = Number(normalizeNumber(text));
      if (!Number.isFinite(value)) throw Error('Invalid number in S column');
      text = value.toPrecision(figures);
      if (/e[+-]?\d+$/i.test(text)) {
        const parts = String(value.toPrecision(figures)).split(/e/i);
        const mantissa = Number(parts[0]).toString();
        text = mantissa + 'e' + parts[1].replace('+', '');
      }
    } else if (m[1] === 'S' && /^-?\d+$/.test(text) && options['table-format']) {
      const fmt = /^(\d+)\.(\d+)$/.exec(options['table-format']);
      if (fmt) text = Number(text).toFixed(Number(fmt[2]));
    }
    if (options['output-decimal-marker']) text = text.replace('.', options['output-decimal-marker']);
    else text = localize(text);
  }
  return text;
}

function alignNumericDecimals(values) {
  const parsed = values.map(value => {
    const m = /^([+-]?)(\d+)(?:\.(\d+))?$/.exec(String(value).trim().replace(',', '.'));
    return m ? {sign: m[1], int: m[2], frac: m[3] || ''} : null;
  });
  if (parsed.some(item => !item)) return values;
  const right = Math.max(...parsed.map(item => item.frac.length));
  if (!right) return values;
  return parsed.map(item => {
    const frac = item.frac.padEnd(right, '0');
    return item.sign + item.int + '.' + frac;
  });
}

export default {
  measure:{
    label:'Measurement', counter:'measurement', document:true,
    parse({title,body,reference,form,locale},node) {
      const out = [node.heading(heading(locale, reference, form!=='line' ? title : ''))];
      const lines = (form==='line' ? title : body).trim().split('\n');
      for (const [i,line] of lines.entries()) {
        if (!line.trim()) continue;
        try {
          out.push(node.equation(measurement(line.trim())));
        } catch (error) {
          throw Error('Reading '+(i+1)+': '+error.message);
        }
      }
      if (out.length===1) throw Error('Expected at least one measurement');
      return out;
    }
  },
  convert:{
    label:'Conversion', counter:'conversion',
    document:true,
    parse({title,body,reference,form,locale},node) {
      const out=[node.heading(heading(locale, reference, body ? title : ''))];
      for (const line of (form==='line'?title:body.trim()).split(/\n+/)) {
        const m=/^([+-]?(?:\d+[.,]?\d*|\.\d+)(?:[eEdD][+-]?\d+)?)\s*(.+?)\s*->\s*(.+)$/.exec(line.trim());
        if(!m)throw Error('Expected value unit -> unit');
        const a=unit(m[2]), b=unit(m[3]);
        if(a.dims.some((v,i)=>v!==b.dims[i]))throw Error('Incompatible dimensions: '+line);
        const value=Number(normalizeNumber(m[1])), result=value*(a.scale/b.scale);
        if(!Number.isFinite(result)||(!result&&/[1-9]/.test(m[1].split(/[eEdD]/i)[0])))throw Error('Conversion out of range');
        const fmt=x=>String(Number(x.toPrecision(12))).replace(/e\+?(-?\d+)/,'\\times10^{$1}');
        out.push(node.equation(fmt(value)+'\\,'+a.tex+'='+fmt(result)+'\\,'+b.tex));
      }
      return out;
    }
  },
  unit: {
    label:'Unit', counter:false,
    parse({title}, node) {
      if (!title.trim()) throw Error('Expected a unit');
      return [node.equation(unit(title).tex)];
    }
  },
  qty: {
    label:'Quantity', counter:false,
    parse({title}, node) {
      return [node.equation(measurement(title.trim()))];
    }
  },
  num: {
    label:'Number', counter:false,
    parse({title}, node) {
      const source = title.trim();
      const hasUnit = /\s+[A-Za-z\\]/.test(source.replace(/[eEdD][+-]?\d+/gi, ''));
      if (hasUnit || (/\s+to\s+/i.test(source) && /\s+[A-Za-z\\]/.test(source))) {
        return [node.equation(measurement(source))];
      }
      if (/\sx\s/i.test(source)) {
        return [node.equation(source.split(/\s+x\s+/i).map(part => formatNumber(part)).join('\\times '))];
      }
      if (/\s+to\s+/i.test(source)) {
        return [node.equation(source.split(/\s+to\s+/i).map(part => formatNumber(part.trim())).join('\\text{ to }'))];
      }
      const parts = splitList(source);
      if (parts.length === 1) return [node.equation(formatNumber(parts[0]))];
      return [node.equation(parts.map(part => formatNumber(part)).join(',\\,'))];
    }
  },
  angle: {
    label:'Angle', counter:false,
    parse({title}, node) {
      const spec = title.trim();
      const tex = spec.includes(';') ? angleTex(spec) : measurement(spec + (/\d$/.test(spec) ? ' deg' : ''));
      if (!tex) throw Error('Expected an angle');
      return [node.equation(tex)];
    }
  },
  duration: {
    label:'Duration', counter:false,
    parse({title}, node) {
      const tex = durationTex(title.trim());
      if (!tex) throw Error('Expected a duration');
      return [node.equation(tex)];
    }
  },
  complexnum: {
    label:'Complex', counter:false,
    parse({title}, node) {
      return [node.equation(measurement(title.trim()))];
    }
  },
  declareunit: {
    label:'Declare unit', counter:false,
    parse({title}) {
      const m = /^([A-Za-z][A-Za-z0-9]{0,23})\s*=\s*(?:([0-9]*\.?[0-9]+)\s+)?(.+)$/.exec(title.trim());
      if (!m) throw Error('Expected name = unit expression');
      const parsed = unit(m[3]);
      const factor = m[2] ? Number(m[2]) : 1;
      custom.set(m[1], {scale: parsed.scale * factor, dims: parsed.dims, tex: '\\mathrm{' + m[1] + '}', symbol: m[1]});
      return [{type:'text', text:'\u200b', indent:0}];
    }
  },
  sisetup: {
    label:'Print options', counter:false,
    parse({title, body}) {
      const spec = (title || body).trim();
      for (const part of spec.split(/[;\n]/).map(item => item.trim()).filter(Boolean)) {
        const m = /^([A-Za-z-]+)\s*=\s*(.+)$/.exec(part);
        if (!m) throw Error('Expected option=value');
        const key = m[1], value = m[2].replace(/^['"]|['"]$/g, '');
        if (key === 'locale' && ['en', 'de', 'fr', 'zh'].includes(value)) {
          print.locale = value;
          print.decimal = value === 'en' ? '.' : ',';
        } else if (key === 'output-decimal-marker' && ['.', ','].includes(value)) print.decimal = value;
        else if (key === 'inter-unit-product' && ['\\,', '\\cdot', ''].includes(value)) print.product = value || '\\,';
        else if (key === 'retain-explicit-plus') print.explicitPlus = value !== 'false';
        else if (key === 'retain-zero-exponent') print.retainZeroExponent = value !== 'false';
        else if (key === 'tight-spacing') print.tight = value === 'true';
        else if (key === 'group-digits') print.group = value !== 'none' && value !== 'false';
        else if (key === 'per-mode' && ['power', 'slash', 'reciprocal'].includes(value)) print.perMode = value === 'reciprocal' ? 'power' : value;
        else throw Error('Unknown print option '+key);
      }
      return [{type:'text', text:'\u200b', indent:0}];
    }
  },
  scol: {
    label:'S column', counter:false, document:true,
    parse({title, body, reference, locale}, node) {
      const lines = body.trim().split(/\n+/);
      const spec = /^columns:\s*(.+)$/.exec(lines[0] || '');
      if (!spec) throw Error('Expected columns: followed by S specifications');
      const columns = spec[1].match(/[lNS](?:\[[^\]]*\])?/g) || spec[1].split(/\s+/);
      const rows = lines.slice(1).map(line => line.split('|').map(cell => cell.trim()));
      if (rows.length < 2 || columns.length !== rows[0].length)
        throw Error('Expected a header and S specifications for every column');
      const formattedRows = rows.map((cells, i) => cells.map((cell, c) =>
        i === 0 || columns[c].startsWith('l') ? cell : scolumn(columns[c], cell)));
      for (let c = 0; c < columns.length; c++) {
        if (!columns[c].startsWith('N')) continue;
        const column = formattedRows.slice(1).map(row => row[c]);
        const aligned = alignNumericDecimals(column);
        aligned.forEach((value, i) => { formattedRows[i + 1][c] = value; });
      }
      const types = columns.map(c => (c.startsWith('l') ? 'l' : 'N')).join('');
      const track = columns.map(c => (c.startsWith('l') ? '*' : 'auto')).join(',');
      const meta = '\u200bct=' + types + '\u200b';
      const out = [node.heading(heading(locale, reference, title))];
      formattedRows.forEach((cells, i) => {
        if (cells.length !== columns.length) throw Error('S column row length mismatch');
        if (i === 0) cells[0] = meta + cells[0];
        out.push(node.row(cells, i === 0, i === 0 ? track : ''));
      });
      return out;
    }
  }
};
