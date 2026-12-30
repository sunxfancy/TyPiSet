import {heading} from './i18n.mjs';

// Dimensions: length, mass, time, current, temperature, amount, luminous intensity.
const units = {
  m:[1,1], g:[1e-3,0,1], s:[1,0,0,1], A:[1,0,0,0,1],
  K:[1,0,0,0,0,1], mol:[1,0,0,0,0,0,1], cd:[1,0,0,0,0,0,0,1],
  L:[1e-3,3], min:[60,0,0,1], h:[3600,0,0,1],
  Hz:[1,0,0,-1], N:[1,1,1,-2], Pa:[1,-1,1,-2],
  J:[1,2,1,-2], W:[1,2,1,-3], C:[1,0,0,1,1], V:[1,2,1,-3,-1]
};
const prefixes = {G:1e9,M:1e6,k:1e3,c:1e-2,m:1e-3,u:1e-6,n:1e-9};

function unit(input) {
  const dims = Array(7).fill(0);
  let scale=1, sign=1;
  if (input.length>120) throw Error('Unit expression too long');
  const tex = input.trim().replace(/\s*([*/])\s*/g,'$1').replace(/\s+/g,'*').split(/([*/])/).map(token=>{
    if (token==='/' || token==='*') {
      sign=token==='/'?-1:1;
      return token==='/'?'/':'\\,';
    }
    const m=/^([a-zA-Z]+)(?:\^?(-?[1-9]))?$/.exec(token);
    if (!m) throw Error('Invalid unit factor '+token);
    let name=m[1], prefix=1;
    if (!Object.hasOwn(units,name) && Object.hasOwn(prefixes,name[0])) {
      prefix=prefixes[name[0]];
      name=name.slice(1);
      if (['min','h'].includes(name)) throw Error('Unexpected prefix on '+name);
    }
    if (!Object.hasOwn(units,name)) throw Error('Unknown unit '+m[1]);
    const [factor,...powers]=units[name], power=Number(m[2]||1);
    scale *= (factor*prefix)**(power*sign);
    powers.forEach((p,i)=>dims[i]+=p*power*sign);
    sign=1;
    const symbol=prefix===1e-6?'\\mu\\mathrm{'+name+'}':'\\mathrm{'+m[1]+'}';
    return symbol+(power===1?'':'^{'+power+'}');
  }).join('');
  if (!Number.isFinite(scale)||!scale) throw Error('Unit scale out of range');
  return {dims,scale,tex};
}

// Keep mantissas as strings: trailing zeros specify the precision of a reading.
function measurement(source) {
  if (source.length > 256) throw Error('Measurement too long');
  const match = /^([+-]?(?:\d+\.?\d*|\.\d+))(?:\((\d+)\))?(?:\((\d+)\))?(?:[eE]([+-]?\d+))?(?:\s*\+\/-\s*((?:\d+\.?\d*|\.\d+))(?:[eE]([+-]?\d+))?)?\s*([A-Za-z].*)$/.exec(source);
  if (!match) throw Error('Expected value, optional uncertainty and unit: '+source);
  const [,value,digits,second,exponent,uncertainty,errorExponent,symbol] = match;
  if ((digits || second) && uncertainty) throw Error('Specify only one uncertainty');
  if (second && !digits) throw Error('Specify the first uncertainty before the second');

  function power(exp) {
    if (exp === undefined) return '';
    if (exp.length > 5) throw Error('Exponent too long');
    return '\\times10^{'+Number(exp)+'}';
  }

  function place(digits) {
    // The integer in parentheses is in units of the last decimal place.
    const places = (value.split('.')[1] || '').length;
    const padded = digits.replace(/^0+(?=\d)/,'').padStart(places+1,'0');
    return places ? padded.slice(0,-places)+'.'+padded.slice(-places) : padded;
  }

  let tex = value;
  if (digits) {
    tex += '\\pm '+place(digits);
    if (second) tex += '\\pm '+place(second);
    tex = '('+tex+')'+power(exponent);
  } else {
    tex += power(exponent);
    if (uncertainty) tex = '('+tex+'\\pm '+uncertainty+power(errorExponent)+')';
  }
  return tex+'\\,'+unit(symbol).tex;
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
  }
};
