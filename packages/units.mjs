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
  rad:[1], sr:[1], deg:[1], arcmin:[1], arcsec:[1]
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
  sievert:'Sv', katal:'kat', radian:'rad', degree:'deg', percent:'percent'
};
const custom = new Map();
const print = {
  locale: 'en',
  decimal: '.',
  product: '\\,',
  retain: true,
  tight: false
};

function unit(input) {
  const dims = Array(7).fill(0);
  let scale=1, sign=1;
  if (input.length>120) throw Error('Unit expression too long');
  const expanded = input.trim().replace(/\\([A-Za-z]+)/g, (_, name) => {
    if (macros[name]) return macros[name];
    if (custom.has(name)) return custom.get(name).symbol;
    throw Error('Unknown unit macro '+name);
  });
  const tex = expanded.replace(/\s*([*/])\s*/g,'$1').replace(/\s+/g,'*').replace(/\./g,'*').split(/([*/])/).map(token=>{
    if (token==='/' || token==='*') {
      sign=token==='/'?-1:1;
      return token==='/'?'/':print.product;
    }
    if (token === 'percent' || token === '%') {
      scale *= (0.01)**sign;
      sign = 1;
      return '\\%';
    }
    const m=/^([a-zA-Z]+)(?:\^?(-?[1-9]\d?))?$/.exec(token);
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
    sign=1;
    const symbol=prefixName==='u'?'\\mu\\mathrm{'+name+'}':'\\mathrm{'+(prefixName+name)+'}';
    return symbol+(power===1?'':'^{'+power+'}');
  }).join('');
  if (!Number.isFinite(scale)||!scale) throw Error('Unit scale out of range');
  return {dims,scale,tex};
}

function localize(text) {
  if (print.decimal === '.') return text;
  return text.replace(/(\d)\.(\d)/g, '$1' + print.decimal + '$2');
}

function numberToken(source) {
  const match = /^[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?$/.exec(source);
  if (!match) throw Error('Invalid number '+source);
  return source;
}

// Keep mantissas as strings: trailing zeros specify the precision of a reading.
function measurement(source) {
  if (source.length > 256) throw Error('Measurement too long');
  const angle = /^([+-]?\d+(?:\.\d+)?)\s*(?:deg|degree|°)\s*(?:(\d+(?:\.\d+)?)\s*(?:arcmin|')\s*)?(?:(\d+(?:\.\d+)?)\s*(?:arcsec|")\s*)?$/.exec(source);
  if (angle) {
    let tex = localize(angle[1]) + '^{\\circ}';
    if (angle[2]) tex += localize(angle[2]) + "'";
    if (angle[3]) tex += localize(angle[3]) + "''";
    return tex;
  }
  const complex = /^([+-]?(?:\d+\.?\d*|\.\d+))\s*([+-])\s*((?:\d+\.?\d*|\.\d+))i(?:\s+([A-Za-z\\].*))?$/.exec(source);
  if (complex) {
    const unitTex = complex[4] ? '\\,' + unit(complex[4]).tex : '';
    return '(' + localize(complex[1]) + complex[2] + localize(complex[3]) + '\\mathrm{i})' + unitTex;
  }
  const range = /^(.+?)\s+(?:to|--|–)\s+(.+)$/.exec(source);
  if (range) return measurement(range[1]) + '\\text{ to }' + measurement(range[2]);
  const list = source.split(/\s*(?:,|;| and )\s*/);
  if (list.length > 1 && list.every(Boolean)) {
    const last = list.at(-1);
    const unitMatch = /^(.*\d)\s+([A-Za-z\\].*)$/.exec(last);
    const shared = unitMatch ? unitMatch[2] : '';
    return list.map((item, i) => {
      const piece = shared && i < list.length - 1 && !/[A-Za-z\\]$/.test(item) ? item + ' ' + shared : item;
      return measurement(piece);
    }).join(list.length === 2 ? '\\text{ and }' : ',\\,');
  }

  const asymmetric = /^([+-]?(?:\d+\.?\d*|\.\d+))(?:[eE]([+-]?\d+))?\s*\+\s*((?:\d+\.?\d*|\.\d+))\s*-\s*((?:\d+\.?\d*|\.\d+))\s+([A-Za-z\\].*)$/.exec(source);
  if (asymmetric) {
    const [, value, exponent, plus, minus, symbol] = asymmetric;
    const power = exponent === undefined ? '' : '\\times10^{' + Number(exponent) + '}';
    return '(' + localize(value) + power + '^{+' + localize(plus) + '}_{-' + localize(minus) + '})\\,' + unit(symbol).tex;
  }
  const described = /^([+-]?(?:\d+\.?\d*|\.\d+)(?:\((\d+)\))?)\s+([A-Za-z\\].*?)\s+\(([^)]{1,32})\)$/.exec(source);
  if (described && !/^(aq|l|s|g)$/.test(described[4])) {
    return measurement(described[1] + ' ' + described[3]) + '\\,\\mathrm{(' + described[4] + ')}';
  }

  const match = /^([+-]?(?:\d+\.?\d*|\.\d+))(?:\((\d+)\))?(?:\((\d+)\))?(?:[eE]([+-]?\d+))?(?:\s*\+\/-\s*((?:\d+\.?\d*|\.\d+))(?:[eE]([+-]?\d+))?)?\s*([A-Za-z\\].*)$/.exec(source);
  if (!match) {
    if (/^[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?$/.test(source)) return localize(source);
    throw Error('Expected value, optional uncertainty and unit: '+source);
  }
  const [,value,digits,second,exponent,uncertainty,errorExponent,symbol] = match;
  if ((digits || second) && uncertainty) throw Error('Specify only one uncertainty');
  if (second && !digits) throw Error('Specify the first uncertainty before the second');

  function power(exp) {
    if (exp === undefined) return '';
    if (exp.length > 5) throw Error('Exponent too long');
    return '\\times10^{'+Number(exp)+'}';
  }

  function place(digits) {
    const places = (value.split('.')[1] || '').length;
    const padded = digits.replace(/^0+(?=\d)/,'').padStart(places+1,'0');
    return places ? padded.slice(0,-places)+'.'+padded.slice(-places) : padded;
  }

  let tex = print.retain ? value : String(Number(value));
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
  const m = /^S(?:\[(.*)\])?$/.exec(spec.trim());
  if (!m) throw Error('Expected an S column specification');
  const options = Object.fromEntries((m[1] || '').split(',').map(part => part.trim()).filter(Boolean).map(part => {
    const pair = /^([A-Za-z-]+)\s*=\s*(.+)$/.exec(part);
    if (!pair) throw Error('Invalid S option '+part);
    return [pair[1], pair[2]];
  }));
  let text = cell.trim();
  if (options['round-mode'] === 'places' && options['round-precision']) {
    const digits = Number(options['round-precision']);
    if (!Number.isInteger(digits) || digits < 0 || digits > 12) throw Error('Invalid round precision');
    text = Number(text).toFixed(digits);
  }
  if (options['output-decimal-marker']) text = text.replace('.', options['output-decimal-marker']);
  return text;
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
        const m=/^([+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)\s*(.+?)\s*->\s*(.+)$/.exec(line.trim());
        if(!m)throw Error('Expected value unit -> unit');
        const a=unit(m[2]), b=unit(m[3]);
        if(a.dims.some((v,i)=>v!==b.dims[i]))throw Error('Incompatible dimensions: '+line);
        const value=Number(m[1]), result=value*(a.scale/b.scale);
        if(!Number.isFinite(result)||(!result&&/[1-9]/.test(m[1].split(/e/i)[0])))throw Error('Conversion out of range');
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
      const parts = title.trim().split(/\s*(?:,| and | to )\s*/);
      if (parts.length === 1) return [node.equation(localize(numberToken(parts[0])))];
      return [node.equation(parts.map(part => localize(numberToken(part))).join(
        / to /.test(title) ? '\\text{ to }' : ',\\,'))];
    }
  },
  angle: {
    label:'Angle', counter:false,
    parse({title}, node) {
      return [node.equation(measurement(title.trim() + (/\d$/.test(title.trim()) ? ' deg' : '')))];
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
        else if (key === 'retain-explicit-plus' || key === 'retain-zero-exponent') print.retain = value !== 'false';
        else if (key === 'tight-spacing') print.tight = value === 'true';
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
      const columns = spec[1].split(/\s+/);
      const rows = lines.slice(1).map(line => line.split('|').map(cell => cell.trim()));
      if (rows.length < 2 || columns.length !== rows[0].length)
        throw Error('Expected a header and S specifications for every column');
      const out = [node.heading(heading(locale, reference, title))];
      rows.forEach((cells, i) => {
        if (cells.length !== columns.length) throw Error('S column row length mismatch');
        const formatted = cells.map((cell, c) => i === 0 || columns[c] === 'l' ? cell : scolumn(columns[c], cell));
        out.push(node.row(formatted, i === 0));
      });
      return out;
    }
  }
};
