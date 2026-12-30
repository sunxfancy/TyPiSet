const hooks = new Map();
function check(ok,msg){if(!ok)throw Error(msg);}
export function style(name,fn){
  check(/^[\w-]+$/.test(name)&&typeof fn==='function'&&!hooks.has(name),'Invalid style hook '+name);
  hooks.set(name,fn);
}
const attr=/^\[([\w:-]+)(?:([\^$*]?=)(?:"([^"]*)"|'([^']*)'|([\w.:-]+)))?\]/;
// Compile An+B once per selector. Positions are one-based, with n >= 0.
function positionTest(source) {
  if(source==='odd')return i=>i%2===1;
  if(source==='even')return i=>i%2===0;
  const expr=/^([+-]?\d*)n(?:\s*([+-])\s*(\d+))?$/.exec(source);
  if(!expr)check(/^[+-]?\d+$/.test(source),'Invalid position '+source);
  const coefficient=expr?.[1];
  const a=!expr?0:coefficient==='-'?-1:coefficient==='+'||!coefficient?1:Number(coefficient);
  const b=expr?Number(expr[3]||0)*(expr[2]==='-'?-1:1):Number(source);
  check(Number.isSafeInteger(a)&&Number.isSafeInteger(b)&&Math.abs(b)<=Number.MAX_SAFE_INTEGER/2,
        'Position out of range '+source);
  if(!a)return i=>i===b;
  return i=>(i-b)%a===0 && (a>0?i>=b:i<=b);
}
function selector(src){
  let score=[0,0,0], path=[];
  for(let token of tokens(src,false)){
    check(token,'Empty selector');
    if(token==='>'||token==='+'||token==='~'){
      check(typeof path.at(-1)==='function','Invalid selector '+src);
      path.push(token);
      continue;
    }
    const tests=[];
    const tag=/^([\w-]+|\*)/.exec(token);
    if(tag){
      if(tag[1]!=='*'){score[2]++;tests.push(n=>n.tag===tag[1]);}
      token=token.slice(tag[0].length);
    }
    while(token){
      const m=/^([#.])([\w-]+)/.exec(token), a=attr.exec(token);
      const nth=/^:nth-(last-)?(child|of-type)\(([^()]*)\)/.exec(token);
      const edge=/^:(first|last|only)-(child|of-type)(?![\w-])/.exec(token);
      const has=/^:has\(\s*>\s*([\w-]+)(?:\s*,\s*>\s*[\w-]+)*\s*\)/.exec(token);
      if(m){
        if(m[1]==='#'){score[0]++;tests.push(n=>n.attrs.id===m[2]);}
        else {score[1]++;tests.push(n=>(n.attrs.class||'').split(/\s+/).includes(m[2]));}
      }else if(a){
        score[1]++;
        const v=a[3]??a[4]??a[5];
        tests.push(n=>{
          if(!Object.hasOwn(n.attrs,a[1]))return false;
          if(v===undefined)return true;
          const text=String(n.attrs[a[1]]);
          if(a[2]==='^=')return v!=='' && text.startsWith(v);
          if(a[2]==='$=')return v!=='' && text.endsWith(v);
          if(a[2]==='*=')return v!=='' && text.includes(v);
          return text===v;
        });
      }else if(nth||edge){
        score[1]++;
        const typed=(nth||edge)[2]==='of-type';
        const reverse=nth?!!nth[1]:edge[1]==='last';
        const matches=nth?positionTest(nth[3].trim()):i=>i===1;
        tests.push(n=>{
          const count=typed?n.parent?.counts.get(n.tag):n.parent?.children.length;
          if(edge?.[1]==='only')return (count??1)===1;
          const i=typed?n.ordinal:n.index;
          return matches(reverse?(count??1)-i+1:i);
        });
      }else if(has){
        // Every alternative is one direct child type. Its specificity is
        // one type, regardless of how many alternatives match.
        const tags=has[0].match(/[\w-]+/g).slice(1);
        check(tags.length<=64,'Too many child types in '+src);
        score[2]++;
        tests.push(n=>tags.some(tag=>n.counts.has(tag)));
      }else if(/^:lang\(/.test(token)){
        const lang=/^:lang\(([\w-]+)\)/.exec(token);
        check(lang,'Unsupported selector '+src);
        score[1]++;
        const want=lang[1].toLowerCase();
        tests.push(n=>{
          for(let p=n;p;p=p.parent){
            const value=String(p.attrs.lang||'').toLowerCase();
            if(value)return value===want||value.startsWith(want+'-');
          }
          return false;
        });
        token=token.slice(lang[0].length);
        continue;
      }else {
        const negated=/^:not\(([^()]*)\)/.exec(token);
        check(negated,'Unsupported selector '+src);
        const inner=selector(negated[1].trim());
        check(!negated[1].includes(' ')&&!/[>+~]/.test(negated[1]),
              'Unsupported selector '+src);
        score[0]+=inner.score[0];
        score[1]+=inner.score[1];
        score[2]+=inner.score[2];
        tests.push(n=>!inner.matches(n));
        token=token.slice(negated[0].length);
        continue;
      }
      token=token.slice((m||a||nth||edge||has)[0].length);
    }
    path.push(n=>tests.every(f=>f(n)));
  }
  check(typeof path.at(-1)==='function'&&path.length<=64,'Invalid selector '+src);
  // Evaluate each ancestor at most once per selector position. In particular,
  // repeated descendant combinators cannot cause exponential backtracking.
  function matches(n) {
    let i = path.length-1;
    if (!path[i](n)) return false;
    let candidates = [n];
    while (i > 0) {
      const relation = path[--i];
      const next = [];
      if (typeof relation === 'string') {
        --i;
        for (const node of candidates) {
          if (relation === '~') {
            const siblings = node.parent?.children || [];
            for (let s = node.index - 2; s >= 0; --s)
              if (path[i](siblings[s])) next.push(siblings[s]);
            continue;
          }
          const relative = relation === '>' ? node.parent :
            node.parent?.children[node.index-2];
          if (relative && path[i](relative)) next.push(relative);
        }
      } else {
        // Candidates are nearest first. A previous sibling shares the
        // same ancestors, so the deepest candidate still covers them all.
        for (let p = candidates[0].parent; p; p = p.parent)
          if (relation(p)) next.push(p);
      }
      if (!next.length) return false;
      candidates = next;
    }
    return true;
  }
  return {matches,score};
}
// Only split selectors outside quoted attribute values and pseudo-class arguments.
function tokens(source, list) {
  const result = [];
  let quote = '', depth = 0, start = 0;
  for (let i = 0; i < source.length; ++i) {
    const ch = source[i];
    if (quote) {
      if (ch === quote) quote = '';
      continue;
    }
    if (ch === '"' || ch === "'") quote = ch;
    else if (ch === '[' || ch === '(') ++depth;
    else if (ch === ']' || ch === ')') --depth;
    else if (!depth && (list ? ch === ',' : ch === '>' || ch === '+' || ch === '~' || /\s/.test(ch))) {
      const token = source.slice(start, i).trim();
      if (list || token) result.push(token);
      if (!list && (ch === '>' || ch === '+' || ch === '~')) result.push(ch);
      start = i + 1;
    }
  }
  check(!quote && !depth, 'Malformed selector ' + source);
  const last = source.slice(start).trim();
  if (last || list) result.push(last);
  return result;
}

// Compile a union of media ranges to a bounded list of ordinary TYPS rectangles.
// Intersect nested clauses here so the reader needs no expression interpreter.
function condition(source, outer = [[0, 20000, 0, 20000]]) {
  const result = new Map();
  const alternatives = source.split(',');
  check(alternatives.length <= 32, 'Too many media alternatives');
  for (const clause of alternatives) {
    const bounds = [0, 20000, 0, 20000];
    for (const term of clause.trim().split(/\s+and\s+/i)) {
      const match = /^\(\s*(?:(min|max)-)?(width|height)\s*(:|<=?|>=?|=)\s*(\d+(?:\.\d+)?|\.\d+)(pt|pc|px|in|mm|cm)\s*\)$/i.exec(term);
      check(match && (!match[1] || match[3] === ':'),
            'Unsupported media condition ' + term);
      const [,prefix,axis,op,raw,unit] = match;
      const value = mediaPoints(raw, unit);
      check(value <= 20000, 'Unsupported media condition ' + term);
      const i = axis.toLowerCase() === 'width' ? 0 : 2;
      if (prefix?.toLowerCase() !== 'max' && !op.startsWith('<'))
        bounds[i] = Math.max(bounds[i], value + (op === '>' ? 1 : 0));
      if (prefix?.toLowerCase() !== 'min' && !op.startsWith('>'))
        bounds[i+1] = Math.min(bounds[i+1], value - (op === '<' ? 1 : 0));
      check(bounds[i] <= bounds[i+1], 'Contradictory media condition ' + source);
    }
    for (const parent of outer) {
      const rect = bounds.map((v,i) => i%2 ? Math.min(v,parent[i]) : Math.max(v,parent[i]));
      if (rect[0] > rect[1] || rect[2] > rect[3]) continue;
      result.set(rect.join(','),rect);
      check(result.size <= 64, 'Too many media intersections');
    }
  }
  check(result.size, 'Contradictory media condition ' + source);
  return [...result.values()];
}

export function rules(css) {
  const stack = [], list = [];
  let pos = 0;
  while (pos < css.length) {
    if (/\s/.test(css[pos])) { ++pos; continue; }
    if (css[pos] === '}') {
      check(stack.length, 'Unexpected CSS close');
      stack.pop();
      ++pos;
      continue;
    }
    const open = css.indexOf('{', pos);
    check(open >= 0, 'Missing CSS block');
    const head = css.slice(pos, open).trim();
    pos = open + 1;
    if (/^@media[\s(]/.test(head)) {
      check(stack.length < 8, 'Media nesting too deep');
      stack.push(condition(head.slice(6), stack.at(-1)));
      continue;
    }
    const end = css.indexOf('}', pos);
    check(end >= 0, 'Unclosed CSS block');
    const selectors = tokens(head, true).map(selector);
    for (const field of css.slice(pos, end).split(';')) {
      if (!field.trim()) continue;
      const m = /^\s*([\w-]+)\s*:\s*([^!{}]+?)\s*(!important)?\s*$/.exec(field);
      check(m, 'Invalid CSS declaration ' + field);
      const [,key,value,important] = m;
      const alternatives = stack.at(-1);
      check(key !== 'typiset-js' || !alternatives, 'Conditional style hooks are not allowed');
      check(key !== 'typiset-citation-ranges' || !alternatives, 'Citation ranges must be static');
      check(key !== 'typiset-bib-order' || !alternatives, 'Bibliography order must be static');
      check(key !== 'typiset-bib-style' || !alternatives, 'Bibliography style must be static');
      check(key !== 'typiset-bib-names' || !alternatives, 'Bibliography names must be static');
      check(key !== 'typiset-numbering' || !alternatives, 'Section labels must be static');
      check(key !== 'typiset-paper' || !alternatives, 'Paper style must be static');
      check(key !== 'text-transform' || !alternatives, 'Text transform must be static');
      const decls = key === 'typiset-js' ? [{key,value}] : declarations(key, value);
      for (const decl of decls) for (const bounds of alternatives || [null]) for (const sel of selectors) {
        check(list.length < 4096, 'Too many CSS declarations');
        list.push({...sel, ...decl, bounds, important: +!!important});
      }
    }
    pos = end + 1;
  }
  check(!stack.length, 'Unclosed media block');
  return list.sort((a,b) => a.important-b.important || a.score[0]-b.score[0] ||
    a.score[1]-b.score[1] || a.score[2]-b.score[2]);
}
const units = {pt:1, pc:12, px:72/96, in:72, mm:72/25.4, cm:72/2.54};
function mediaPoints(raw, unit) {
  return Math.round(Number(raw) * units[unit.toLowerCase()]);
}
function textColor(value){
  const v=String(value).trim().toLowerCase();
  const names={aliceblue:0xf0f8ff,antiquewhite:0xfaebd7,aqua:0x00ffff,aquamarine:0x7fffd4,
    azure:0xf0ffff,beige:0xf5f5dc,bisque:0xffe4c4,black:0,blanchedalmond:0xffebcd,blue:0x0000ff,
    blueviolet:0x8a2be2,brown:0xa52a2a,burlywood:0xdeb887,cadetblue:0x5f9ea0,chartreuse:0x7fff00,
    chocolate:0xd2691e,coral:0xff7f50,cornflowerblue:0x6495ed,cornsilk:0xfff8dc,crimson:0xdc143c,
    cyan:0x00ffff,darkblue:0x00008b,darkcyan:0x008b8b,darkgoldenrod:0xb8860b,darkgray:0xa9a9a9,
    darkgrey:0xa9a9a9,darkgreen:0x006400,darkkhaki:0xbdb76b,darkmagenta:0x8b008b,
    darkolivegreen:0x556b2f,darkorange:0xff8c00,darkorchid:0x9932cc,darkred:0x8b0000,
    darksalmon:0xe9967a,darkseagreen:0x8fbc8f,darkslateblue:0x483d8b,darkslategray:0x2f4f4f,
    darkslategrey:0x2f4f4f,darkturquoise:0x00ced1,darkviolet:0x9400d3,deeppink:0xff1493,
    deepskyblue:0x00bfff,dimgray:0x696969,dimgrey:0x696969,dodgerblue:0x1e90ff,firebrick:0xb22222,
    floralwhite:0xfffaf0,forestgreen:0x228b22,fuchsia:0xff00ff,gainsboro:0xdcdcdc,
    ghostwhite:0xf8f8ff,gold:0xffd700,goldenrod:0xdaa520,gray:0x808080,grey:0x808080,
    green:0x008000,greenyellow:0xadff2f,honeydew:0xf0fff0,hotpink:0xff69b4,indianred:0xcd5c5c,
    indigo:0x4b0082,ivory:0xfffff0,khaki:0xf0e68c,lavender:0xe6e6fa,lavenderblush:0xfff0f5,
    lawngreen:0x7cfc00,lemonchiffon:0xfffacd,lightblue:0xadd8e6,lightcoral:0xf08080,
    lightcyan:0xe0ffff,lightgoldenrodyellow:0xfafad2,lightgray:0xd3d3d3,lightgrey:0xd3d3d3,
    lightgreen:0x90ee90,lightpink:0xffb6c1,lightsalmon:0xffa07a,lightseagreen:0x20b2aa,
    lightskyblue:0x87cefa,lightslategray:0x778899,lightslategrey:0x778899,lightsteelblue:0xb0c4de,
    lightyellow:0xffffe0,lime:0x00ff00,limegreen:0x32cd32,linen:0xfaf0e6,magenta:0xff00ff,
    maroon:0x800000,mediumaquamarine:0x66cdaa,mediumblue:0x0000cd,mediumorchid:0xba55d3,
    mediumpurple:0x9370db,mediumseagreen:0x3cb371,mediumslateblue:0x7b68ee,
    mediumspringgreen:0x00fa9a,mediumturquoise:0x48d1cc,mediumvioletred:0xc71585,
    midnightblue:0x191970,mintcream:0xf5fffa,mistyrose:0xffe4e1,moccasin:0xffe4b5,
    navajowhite:0xffdead,navy:0x000080,oldlace:0xfdf5e6,olive:0x808000,olivedrab:0x6b8e23,
    orange:0xffa500,orangered:0xff4500,orchid:0xda70d6,palegoldenrod:0xeee8aa,
    palegreen:0x98fb98,paleturquoise:0xafeeee,palevioletred:0xdb7093,papayawhip:0xffefd5,
    peachpuff:0xffdab9,peru:0xcd853f,pink:0xffc0cb,plum:0xdda0dd,powderblue:0xb0e0e6,
    purple:0x800080,rebeccapurple:0x663399,red:0xff0000,rosybrown:0xbc8f8f,royalblue:0x4169e1,
    saddlebrown:0x8b4513,salmon:0xfa8072,sandybrown:0xf4a460,seagreen:0x2e8b57,seashell:0xfff5ee,
    sienna:0xa0522d,silver:0xc0c0c0,skyblue:0x87ceeb,slateblue:0x6a5acd,slategray:0x708090,
    slategrey:0x708090,snow:0xfffafa,springgreen:0x00ff7f,steelblue:0x4682b4,tan:0xd2b48c,
    teal:0x008080,thistle:0xd8bfd8,tomato:0xff6347,turquoise:0x40e0d0,violet:0xee82ee,
    wheat:0xf5deb3,white:0xffffff,whitesmoke:0xf5f5f5,yellow:0xffff00,yellowgreen:0x9acd32};
  if(Object.hasOwn(names,v))return names[v];
  if(/^#[\da-f]{3}$/.test(v))return parseInt(v.slice(1).replace(/./g,'$&$&'),16);
  if(/^#[\da-f]{4}$/.test(v)){
    check(v[4]==='f','Unsupported text color '+value);
    return parseInt(v.slice(1,4).replace(/./g,'$&$&'),16);
  }
  if(/^#[\da-f]{6}$/.test(v))return parseInt(v.slice(1),16);
  if(/^#[\da-f]{8}$/.test(v)){
    check(v.slice(7)==='ff','Unsupported text color '+value);
    return parseInt(v.slice(1,7),16);
  }
  const rgb=/^rgba?\(\s*(\d{1,3})\s*[, ]\s*(\d{1,3})\s*[, ]\s*(\d{1,3})(?:\s*[,/]\s*(1|1\.0+|0?\.\d+%?|100%))?\s*\)$/.exec(v);
  if(rgb&&rgb.slice(1,4).every(c=>+c<256)){
    if(rgb[4]!==undefined){
      const alpha=rgb[4].endsWith('%')?Number(rgb[4].slice(0,-1))/100:Number(rgb[4]);
      check(alpha===1,'Unsupported text color '+value);
    }
    return rgb.slice(1,4).reduce((n,c)=>256*n+(+c),0);
  }
  const hsl=/^hsla?\(\s*(-?\d+(?:\.\d+)?)\s*[, ]\s*(\d+(?:\.\d+)?)%\s*[, ]\s*(\d+(?:\.\d+)?)%(?:\s*[,/]\s*(1|1\.0+|0?\.\d+%?|100%))?\s*\)$/.exec(v);
  if(hsl){
    if(hsl[4]!==undefined){
      const alpha=hsl[4].endsWith('%')?Number(hsl[4].slice(0,-1))/100:Number(hsl[4]);
      check(alpha===1,'Unsupported text color '+value);
    }
    return hslToRgb(+hsl[1], +hsl[2], +hsl[3]);
  }
  throw Error('Unsupported text color '+value);
}
function hslToRgb(h,s,l){
  s/=100; l/=100;
  const k=n=>(n+h/30)%12;
  const a=s*Math.min(l,1-l);
  const f=n=>l-a*Math.max(-1,Math.min(k(n)-3,Math.min(9-k(n),1)));
  return [f(0),f(8),f(4)].reduce((n,c)=>256*n+Math.round(c*255),0);
}
// The rule ID is part of TYPS. Static properties 1–5 have legacy slots.
// Later properties share the same records as conditional declarations.
const properties = [
  null,
  {key:'size', name:'font-size', min:6, max:72, inherit:true},
  {key:'face', inherit:true},
  {key:'inset', name:'margin-left', min:0, max:256},
  {key:'color', inherit:true},
  {key:'firstIndent', name:'text-indent', min:0, max:100, inherit:true},
  {key:'lineHeight', name:'line-height', min:1, max:256, inherit:true},
  {key:'marginTop', name:'margin-top', min:0, max:256},
  {key:'marginBottom', name:'margin-bottom', min:0, max:256},
  {key:'balance', inherit:true},
  {key:'alignment', inherit:true},
  {key:'columnSpan', inherit:false},
  {key:'folio', inherit:false},
  {key:'sectionLabel', inherit:false},
  {key:'columnGap', inherit:false},
  {key:'breakBefore', inherit:false},
  {key:'breakInside', inherit:false},
  {key:'breakAfter', inherit:false},
  {key:'floating', inherit:false},
  {key:'hyphens', inherit:true},
  {key:'runningHead', inherit:false},
  {key:'weight', inherit:true},
  {key:'slant', inherit:true},
  {key:'orphans', inherit:true},
  {key:'widows', inherit:true},
  {key:'citationRanges', inherit:true},
  {key:'lineNumbers', inherit:false},
  {key:'hangingIndent', inherit:true},
  {key:'bibNames', inherit:false},
  {key:'bibStyle', inherit:false},
  {key:'bibOrder', inherit:false},
  {key:'groupKeep', inherit:false},
  {key:'groupBefore', inherit:false},
  {key:'groupAfter', inherit:false},
  {key:'captionGap', name:'caption-gap', min:0, max:256, inherit:true},
  {key:'panelColumns', inherit:false},
  {key:'panelAlign', inherit:false},
  {key:'tableRowPadding', name:'table-row-padding', min:0, max:72, inherit:true},
  {key:'tableRuleGap', name:'table-rule-gap', min:0, max:72, inherit:true},
  {key:'panelWeight', inherit:false},
  {key:'insetRight', name:'margin-right', min:0, max:256},
  {key:'paddingLeft', name:'padding-left', min:0, max:256},
  {key:'paddingRight', name:'padding-right', min:0, max:256},
  {key:'paddingTop', name:'padding-top', min:0, max:256},
  {key:'paddingBottom', name:'padding-bottom', min:0, max:256},
  {key:'background', inherit:false},
  {key:'decoration', inherit:false},
  {key:'letterSpacing', name:'letter-spacing', min:0, max:20000, inherit:true},
  {key:'fontFamily', inherit:true},
  {key:'whiteSpace', inherit:true},
  {key:'borderWidth', name:'border-width', min:0, max:16},
  {key:'borderColor', inherit:false},
  {key:'wordSpacing', name:'word-spacing', min:0, max:20000, inherit:true},
  {key:'paper', inherit:false}
];
const byKey = new Map(properties.slice(1).map((p,i)=>[p.key,{...p,id:i+1}]));
const lengths = new Map(properties.filter(p=>p?.name).map(p=>[p.name,p]));
function parseLength(value) {
  const m = /^(\d+(?:\.\d+)?|\.\d+)(pt|pc|px|in|mm|cm|em|rem)?$/i.exec(value);
  if (!m) return null;
  const n = Number(m[1]);
  const unit = m[2]?.toLowerCase();
  if (!unit) return n === 0 ? {pt:0} : null;
  if (unit === 'em' || unit === 'rem') return {[unit]: n};
  return {pt: Math.round(n * units[unit])};
}
function lengthInPoints(value) {
  const parsed = parseLength(value);
  return parsed && parsed.pt !== undefined ? parsed.pt : NaN;
}
function relativeLength(parsed, em, rem) {
  if (!parsed) return NaN;
  if (parsed.pt !== undefined) return parsed.pt;
  if (parsed.em !== undefined) return Math.round(parsed.em * em);
  return Math.round(parsed.rem * rem);
}

function splitValues(value) {
  return value.trim().split(/\s+/);
}
function boxValues(value) {
  const parts = splitValues(value);
  check(parts.length >= 1 && parts.length <= 4, 'Invalid box value ' + value);
  if (parts.length === 1) return [parts[0], parts[0], parts[0], parts[0]];
  if (parts.length === 2) return [parts[0], parts[1], parts[0], parts[1]];
  if (parts.length === 3) return [parts[0], parts[1], parts[2], parts[1]];
  return parts;
}
function declarations(k,v) {
  if (k === 'margin' || k === 'padding') {
    const [top, right, bottom, left] = boxValues(v);
    return [
      declaration(k + '-top', top),
      declaration(k + '-right', right),
      declaration(k + '-bottom', bottom),
      declaration(k + '-left', left)
    ];
  }
  if (k === 'background') return [declaration('background-color', v)];
  if (k === 'text-decoration-line') return [declaration('text-decoration', v)];
  if (k === 'border' || k === 'border-top' || k === 'border-right' ||
      k === 'border-bottom' || k === 'border-left') {
    if (v === 'none' || v === '0') return [declaration('border-width', '0')];
    const parts = splitValues(v);
    check(parts.length >= 1 && parts.length <= 3, 'Invalid border ' + v);
    const width = parts.find(part => parseLength(part) || part === '0') || '1pt';
    const color = parts.find(part => {
      try { textColor(part); return true; } catch { return false; }
    }) || 'black';
    return [declaration('border-width', width), declaration('border-color', color)];
  }
  if (k === 'font') {
    const parts = splitValues(v);
    const size = parts.find(part => /(?:pt|pc|px|in|mm|cm|em|rem)$/i.test(part));
    check(size, 'Invalid font ' + v);
    const out = [declaration('font-size', size)];
    if (parts.includes('italic') || parts.includes('oblique')) out.push(declaration('font-style', 'italic'));
    if (parts.includes('bold') || parts.some(part => /^[6-9]00$/.test(part)))
      out.push(declaration('font-weight', 'bold'));
    const family = parts.find(part => /^(serif|sans-serif|monospace|times|courier|arial|helvetica)$/i.test(part));
    if (family) out.push(declaration('font-family', family));
    return out;
  }
  return [declaration(k, v)];
}

function declaration(k,v) {
  if (k === 'orphans' || k === 'widows') {
    check(/^[1-9]\d{0,2}$/.test(v) && Number(v) <= 255, 'Invalid ' + k + ' line count');
    return {key:k,value:Number(v)};
  }
  if (k === 'hyphens') {
    const value = ['manual','auto','none'].indexOf(v);
    if (value >= 0) return {key:'hyphens',value: value === 2 ? 0 : value};
  }
  if (k === 'float') {
    const value = ['none','top','bottom','auto'].indexOf(v);
    if (value >= 0) return {key:'floating',value};
  }
  if (k === 'break-after' || k === 'page-break-after') {
    const mapped = v === 'always' ? 'page' : v;
    const value = ['auto', 'avoid', 'column', 'page'].indexOf(mapped);
    if (value >= 0) return {key:'breakAfter',value};
  }
  if (k === 'break-inside' || k === 'page-break-inside') {
    const value = ['auto', 'avoid'].indexOf(v);
    if (value >= 0) return {key:'breakInside',value};
  }
  if (k === 'break-before' || k === 'page-break-before') {
    const mapped = v === 'always' ? 'page' : v;
    const value = ['auto', 'column', 'page'].indexOf(mapped);
    if (value >= 0) return {key:'breakBefore',value};
  }
  if (k === 'background-color') {
    return {key:'background',value:textColor(v)};
  }
  if (k === 'text-decoration') {
    const token = splitValues(v)[0];
    const value = ['none','underline'].indexOf(token);
    if (value >= 0) return {key:'decoration',value};
  }
  if (k === 'letter-spacing') {
    if (v === 'normal') return {key:'letterSpacing',value:0};
    const m = /^(\d+(?:\.\d+)?|\.\d+)(pt|pc|px|in|mm|cm|em|rem)$/i.exec(v);
    check(m, 'Invalid letter-spacing ' + v);
    const n = Number(m[1]);
    const unit = m[2].toLowerCase();
    if (unit === 'em' || unit === 'rem')
      return {key:'letterSpacing', relative: {[unit]: n}, milli: true};
    const milli = Math.round(n * units[unit] * 1000);
    check(milli >= 0 && milli <= 20000, 'Invalid letter-spacing ' + v);
    return {key:'letterSpacing',value: milli};
  }
  if (k === 'column-gap') {
    const value = lengthInPoints(v);
    if (value >= 0 && value <= 72) return {key:'columnGap',value};
  }
  if (k === 'typiset-line-numbers') {
    const value = ['none', 'page', 'continuous'].indexOf(v);
    if (value >= 0) return {key:'lineNumbers',value};
  }
  if (k === 'typiset-citation-ranges') {
    const value = ['none', 'compact'].indexOf(v);
    if (value >= 0) return {key:'citationRanges',value};
  }
  if (k === 'typiset-bib-order') {
    const value = ['citation', 'author', 'pinyin'].indexOf(v);
    if (value >= 0) return {key:'bibOrder',value};
  }
  if (k === 'typiset-bib-style') {
    const value = ['default', 'ieee', 'acm'].indexOf(v);
    if (value >= 0) return {key:'bibStyle',value};
  }
  if (k === 'typiset-bib-names') {
    const value = ['source', 'initials', 'full'].indexOf(v);
    if (value >= 0) return {key:'bibNames',value};
  }
  if (k === 'typiset-numbering') {
    const value = ['decimal', 'upper-roman', 'upper-alpha', 'none', 'appendix'].indexOf(v);
    if (value >= 0) return {key:'sectionLabel',value};
  }
  if (k === 'typiset-running-head') {
    const value = ['none','title','section','conference','journal'].indexOf(v);
    if (value >= 0) return {key:'runningHead',value};
  }
  if (k === 'typiset-folio') {
    const value = ['auto', 'none', 'header'].indexOf(v);
    if (value >= 0) return {key:'folio',value};
  }
  if (k === 'typiset-paper') {
    const value = ['default', 'acm', 'ieee'].indexOf(v);
    if (value >= 0) return {key:'paper',value};
  }
  if (k === 'panel-weight' && /^(?:[1-9]\d?|100)$/.test(v))
    return {key:'panelWeight',value:Number(v)};
  if (k === 'panel-columns' && /^(auto|[1-8])$/.test(v))
    return {key:'panelColumns',value:v==='auto'?0:Number(v)};
  if (k === 'panel-align') {
    const value = ['top','center','bottom','caption'].indexOf(v);
    if (value >= 0) return {key:'panelAlign',value};
  }
  if (k === 'column-span') {
    const value = ['auto', 'none', 'all'].indexOf(v);
    if (value >= 0) return {key:'columnSpan',value};
  }
  if (k === 'text-align') {
    const mapped = v === 'start' ? 'left' : v === 'end' ? 'right' : v;
    const value = ['auto', 'left', 'center', 'right', 'justify'].indexOf(mapped);
    if (value >= 0) return {key:'alignment',value};
  }
  if (k === 'text-wrap') {
    const value = ['auto', 'balance', 'pretty'].indexOf(v);
    if (value >= 0) return {key:'balance',value};
  }
  if (k === 'font-weight') {
    if (v === 'normal' || v === 'bold')
      return {key:'face',axis:'weight',value:v === 'bold' ? 1 : 0};
    if (/^[1-9]00$/.test(v))
      return {key:'face',axis:'weight',value: Number(v) >= 600 ? 1 : 0};
  }
  if (k === 'font-style' && ['italic','oblique','normal'].includes(v))
    return {key:'face',axis:'slant',value:v === 'normal' ? 0 : 1};
  if (k === 'color') return {key:'color',value:textColor(v)};
  if (k === 'line-height') {
    if (v === 'normal') return {key:'lineHeight',value:0};
    if (/^(?:\d+(?:\.\d+)?|\.\d+)$/.test(v)) {
      const ratio = Number(v);
      check(ratio >= .001 && ratio <= 8, 'Invalid line-height multiplier');
      // Preserve the multiplier across inheritance and target-specific font changes.
      return {key:'lineHeight',value:256 + Math.round(ratio * 1000)};
    }
    const percent = /^(\d+(?:\.\d+)?|\.\d+)%$/.exec(v);
    if (percent) {
      const ratio = Number(percent[1]) / 100;
      check(ratio >= .001 && ratio <= 8, 'Invalid line-height multiplier');
      return {key:'lineHeight',value:256 + Math.round(ratio * 1000)};
    }
    const em = /^(\d+(?:\.\d+)?|\.\d+)em$/i.exec(v);
    if (em) {
      const ratio = Number(em[1]);
      check(ratio >= .001 && ratio <= 8, 'Invalid line-height multiplier');
      return {key:'lineHeight',value:256 + Math.round(ratio * 1000)};
    }
  }
  if (k === 'font-family') {
    const name = splitValues(v.replace(/["']/g, ''))[0].toLowerCase();
    const family = {serif:1, times:1, 'times-new-roman':1, monospace:2, courier:2,
                    'courier-new':2, 'sans-serif':3, sans:3, arial:3, helvetica:3}[name];
    check(family, 'Unsupported font-family ' + v);
    return {key:'fontFamily',value:family};
  }
  if (k === 'white-space') {
    const value = ['normal','nowrap','pre','pre-wrap'].indexOf(v);
    if (value >= 0) return {key:'whiteSpace',value: value === 3 ? 2 : value};
  }
  if (k === 'border-color') return {key:'borderColor',value:textColor(v)};
  if (k === 'word-spacing') {
    if (v === 'normal') return {key:'wordSpacing',value:0};
    const m = /^(\d+(?:\.\d+)?|\.\d+)(pt|pc|px|in|mm|cm)$/i.exec(v);
    check(m, 'Invalid word-spacing ' + v);
    const milli = Math.round(Number(m[1]) * units[m[2].toLowerCase()] * 1000);
    check(milli >= 0 && milli <= 20000, 'Invalid word-spacing ' + v);
    return {key:'wordSpacing',value:milli};
  }
  if (k === 'text-transform') {
    const value = ['none','uppercase','lowercase','capitalize'].indexOf(v);
    check(value >= 0, 'Unsupported style text-transform=' + v);
    return {key:'transform',value};
  }
  if (k === 'text-indent') {
    const match = /^(?:hanging\s+(\S+)|(\S+)\s+hanging)$/.exec(v);
    if (match) {
      const token = match[1] || match[2];
      const parsed = parseLength(token);
      check(parsed, 'Unsupported style ' + k + '=' + v);
      if (parsed.pt !== undefined) {
        if (parsed.pt >= 0 && parsed.pt <= 100) return {key:'firstIndent',value:0,hanging:parsed.pt};
      } else return {key:'firstIndent',value:0,hangingRelative:parsed};
    }
  }
  const p = lengths.get(k);
  if (p) {
    const parsed = parseLength(v);
    check(parsed, 'Unsupported style ' + k + '=' + v);
    if (parsed.pt !== undefined) {
      if (parsed.pt >= p.min && parsed.pt <= p.max) return {key:p.key,value:parsed.pt};
    } else return {key:p.key, relative: parsed};
  }
  throw Error('Unsupported style ' + k + '=' + v);
}

export function compute(n,list) {
  // Nested list items are independent flow blocks. Give them a default
  // left margin before author rules and target-specific overrides.
  const style = n.listDepth ? {inset:16*n.listDepth} : {};
  // A DSL environment has no physical box of its own. Its immediate rows
  // share span and float settings unless a row explicitly opts out. Do not propagate to
  // inline runs, document sections or unrelated following paragraphs.
  // Footnotes use their own size and indentation. A body ratio scales
  // with the note face. A fixed body step resets to natural leading,
  // including when a media query overrides a previously inherited ratio.
  const note = n.tag==='footnote';
  const inherits = key => {
    if(note && ['size','firstIndent','hangingIndent'].includes(key))return false;
    if (key === 'transform') return true;
    return byKey.get(key).inherit ||
      ((key==='columnSpan' || key==='floating' || key==='panelColumns' || key==='panelAlign') && n.parent.packageGroup && !n.inline);
  };
  const inheritedValue = (key,value) =>
    note && key==='lineHeight' && value<=256 ? 0 : value;
  if (n.parent) {
    for (const [key,value] of Object.entries(n.parent.style))
      if (inherits(key)) style[key] = inheritedValue(key,value);
  }
  // Inherited candidates precede every matching child declaration, even
  // when the parent's selector had higher specificity.
  let pending = n.parent ? n.parent.pending.filter(r=>inherits(r.key)) : [];
  if(note)pending=pending.map(r=>({...r,value:inheritedValue(r.key,r.value)}));
  function emBasis(rule) {
    if (rule.key === 'size') return n.parent?.style?.size || 12;
    return style.size || n.parent?.style?.size || 12;
  }
  function remBasis() {
    let root = n;
    while (root.parent) root = root.parent;
    return root.style?.size || 12;
  }
  function resolveRule(rule) {
    const next = {...rule};
    if (rule.relative) {
      const raw = rule.relative.em ?? rule.relative.rem;
      const basis = rule.relative.em !== undefined ? emBasis(rule) : remBasis();
      const pt = raw * basis;
      const spec = byKey.get(rule.key);
      const value = rule.milli ? Math.round(pt * 1000) : Math.round(pt);
      check(Number.isFinite(value) && value >= spec.min && value <= spec.max,
            'Unsupported style ' + rule.key);
      next.value = value;
    }
    if (rule.hangingRelative) {
      const hanging = relativeLength(rule.hangingRelative, emBasis(rule), remBasis());
      check(hanging >= 0 && hanging <= 100, 'Unsupported style text-indent');
      next.hanging = hanging;
    }
    return next;
  }
  const relatives = [];
  function apply(rule) {
    rule = resolveRule(rule);
    const {key,value,bounds} = rule;
    // Cascade both halves together, including explicit zeroes and media overrides.
    if (key === 'firstIndent')
      apply({key:'hangingIndent',value:rule.hanging ?? 0,bounds,relative:rule.hangingRelative});
    check(!n.inline || (!bounds && (key === 'face' || key === 'color' || key === 'decoration' ||
          key === 'fontFamily' || key === 'transform')),
          'Unsupported inline style on ' + n.tag);
    if (bounds) {
      pending.push(rule);
    } else {
      // A stronger unconditional declaration shadows every earlier candidate.
      if (rule.axis) {
        // Faces 1..4 encode the independent weight and slant bits plus one.
        const bits = (style.face || 1) - 1;
        style.face = 1 + (rule.axis === 'weight' ? (bits & 2) | value : (bits & 1) | (value << 1));
      } else style[key] = value;
      pending = pending.filter(r => r.key !== key || r.axis !== rule.axis);
      for (let i = relatives.length - 1; i >= 0; --i)
        if (relatives[i].key === key) relatives.splice(i, 1);
      if (rule.relative || rule.hangingRelative) relatives.push(rule);
    }
  }
  let name;
  for (const rule of list) {
    if (!rule.matches(n)) continue;
    if (rule.key === 'typiset-js') name = rule.value;
    else apply(rule);
  }
  if (name) {
    check(hooks.has(name),'Missing style hook '+name);
    const result = hooks.get(name)(Object.freeze({tag:n.tag,attrs:Object.freeze({...n.attrs}),
      index:n.index,ordinal:n.ordinal,text:n.text||''}));
    check(result && Object.getPrototypeOf(result) === Object.prototype,'Expected style object');
    for (const [key,value] of Object.entries(result))
      for (const decl of declarations(key, value)) apply(decl);
  }
  // Font size can arrive after a relative length in the same cascade.
  relatives.sort((a,b) => (a.key === 'size' ? 0 : 1) - (b.key === 'size' ? 0 : 1));
  for (const rule of relatives) apply(rule);
  pending = pending.map(resolveRule);
  check(pending.length <= 256, 'Too many matched conditions');
  n.style = style;
  n.pending = pending;
}

export function styleFields(n) {
  const {face=0,size=0,inset=0,color=-1,firstIndent=0} = n.style;
  const fields = [size,face,inset,color,firstIndent];
  for (let id = 6; id < properties.length; ++id) {
    const key = properties[id].key;
    if (Object.hasOwn(n.style,key))
      fields.push(0,20000,0,20000,id,n.style[key]);
  }
  for (const {bounds,key,value,axis} of n.pending)
    fields.push(...bounds,byKey.get(axis || key).id,value);
  return fields;
}
