import {bibStyles} from '../packages/bibliography.mjs';
import {findLocale} from '../packages/i18n.mjs';
// Fixed IDs in the native layout format, independent of package registration order.
const layoutLocales = new Map([
  'en','en-GB','zh-CN','zh-TW','de','fr','es','ja','it','pt','nl','ru','ar','pl',
  'sv','ca','cs','da','fi','hu','tr','ro','nb','uk','el','he','sk','hr','bg','sl',
  'lt','lv','et','is','id','vi','ga','cy','eu','gl','af','sr'
].map((tag, index) => [tag, index + 1]));

export function layoutLanguage(tag) {
  if (layoutLocales.has(tag)) return tag;
  const base = findLocale(tag.split('-')[0]);
  return layoutLocales.has(base) ? base : 'en';
}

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
      check(!alternatives || !['typiset-label','typiset-label-display','typiset-run-in',
        'typiset-number-suffix','typiset-affiliations','typiset-appendix-position'].includes(key),
        'Structural styles must be static');
      check(key !== 'list-style-type' || !alternatives, 'List markers must be static');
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
const namedColors = {
  black:0,silver:0xc0c0c0,gray:0x808080,grey:0x808080,white:0xffffff,
  maroon:0x800000,red:0xff0000,purple:0x800080,fuchsia:0xff00ff,magenta:0xff00ff,green:0x008000,
  lime:0x00ff00,olive:0x808000,yellow:0xffff00,navy:0x000080,blue:0x0000ff,
  teal:0x008080,aqua:0x00ffff,cyan:0x00ffff,orange:0xffa500,rebeccapurple:0x663399,
  apricot:0xfbb982,aquamarine:0x00b5be,bittersweet:0xc04f17,bluegreen:0x00b3b8,
  blueviolet:0x473992,brickred:0xb6321c,brown:0x792500,burntorange:0xf7921d,
  cadetblue:0x74729a,carnationpink:0xf282b4,cerulean:0x00a2e3,cornflowerblue:0x41b0e4,
  cyan:0x00ffff,dandelion:0xfdbc42,darkorchid:0xa4538a,emerald:0x00a99d,forestgreen:0x009b55,
  fuchsia:0x8c368c,goldenrod:0xffdf42,gray:0x808080,greenyellow:0xdfe674,junglegreen:0x00a99a,
  lavender:0xf49ec4,limegreen:0x8dc73e,magenta:0xec008c,mahogany:0xa9341f,maroon:0xb03060,
  melon:0xf89e7b,midnightblue:0x006795,mulberry:0xa93c93,navyblue:0x006eb8,olivegreen:0x3c8031,
  orchid:0xaf72b0,orangered:0xed135a,orange:0xf58137,orchid:0xaf72b0,peach:0xf7965a,
  periwinkle:0x7977b8,pinegreen:0x008b72,plum:0x92268f,processblue:0x00b0f0,purple:0x99479b,
  rawsienna:0x8c591a,redorange:0xf26035,redviolet:0xa1246b,rhodamine:0xef559f,royalblue:0x0071bc,
  royalpurple:0x613f99,rubinered:0xed017d,salmon:0xf69289,seagreen:0x3fbc9d,sepia:0x671800,
  skyblue:0x46c5dd,springgreen:0xc6dc67,tan:0xda9d76,tealblue:0x00ae9a,thistle:0xd883b7,
  turquoise:0x00b4ce,violet:0x58429b,violetred:0xef58a0,wildstrawberry:0xee2967,
  yellowgreen:0x98cc70,yelloworange:0xf7941d,darkgray:0xa9a9a9,lightgray:0xd3d3d3,
  pink:0xffc0cb,gold:0xffd700,indigo:0x4b0082,crimson:0xdc143c,coral:0xff7f50
};
function clampByte(n){return Math.max(0,Math.min(255,Math.round(n)));}
function packRgb(r,g,b){return (clampByte(r)<<16)|(clampByte(g)<<8)|clampByte(b);}
function unpack(c){return [(c>>16)&255,(c>>8)&255,c&255];}
function mixRgb(a,b,percent){
  const t=Math.max(0,Math.min(100,percent))/100;
  const A=unpack(a), B=unpack(b);
  return packRgb(A[0]*(t)+B[0]*(1-t), A[1]*t+B[1]*(1-t), A[2]*t+B[2]*(1-t));
}
function parseAtom(v){
  if(Object.hasOwn(namedColors,v))return namedColors[v];
  if(/^#[\da-f]{3}$/.test(v))return parseInt(v.slice(1).replace(/./g,'$&$&'),16);
  if(/^#[\da-f]{6}$/.test(v))return parseInt(v.slice(1),16);
  let html=/^html\(?#?([\da-f]{6})\)?$/.exec(v);
  if(html)return parseInt(html[1],16);
  let m=/^rgb\(\s*([\d.]+)\s*,\s*([\d.]+)\s*,\s*([\d.]+)\s*\)$/.exec(v);
  if(m){
    const nums=m.slice(1).map(Number);
    if(nums.every(n=>n>=0&&n<=1) && nums.some(n=>n<=1 && !Number.isInteger(n) || n<=1) && nums.every(n=>n<=1))
      return packRgb(nums[0]*255,nums[1]*255,nums[2]*255);
    if(nums.every(n=>n>=0&&n<=255))return packRgb(nums[0],nums[1],nums[2]);
  }
  m=/^cmy\(\s*([\d.]+)\s*,\s*([\d.]+)\s*,\s*([\d.]+)\s*\)$/.exec(v);
  if(m){
    let [c,mgn,y]=m.slice(1).map(Number);
    const scale=[c,mgn,y].every(n=>n<=1)?1:0.01;
    c*=scale; mgn*=scale; y*=scale;
    return packRgb(255*(1-c),255*(1-mgn),255*(1-y));
  }
  m=/^wave\(\s*([\d.]+)\s*\)$/.exec(v);
  if(m){
    const w=Number(m[1]);
    let r=0,g=0,b=0;
    if(w>=380&&w<440){r=-(w-440)/60;b=1;}
    else if(w<490){g=(w-440)/50;b=1;}
    else if(w<510){g=1;b=-(w-510)/20;}
    else if(w<580){r=(w-510)/70;g=1;}
    else if(w<645){r=1;g=-(w-645)/65;}
    else if(w<=780){r=1;}
    let f=1;
    if(w>=380&&w<420)f=0.3+0.7*(w-380)/40;
    else if(w>700&&w<=780)f=0.3+0.7*(780-w)/80;
    if(w>=380&&w<=780)return packRgb(r*f*255,g*f*255,b*f*255);
  }
  m=/^cmyk\(\s*([\d.]+)\s*,\s*([\d.]+)\s*,\s*([\d.]+)\s*,\s*([\d.]+)\s*\)$/.exec(v);
  if(m){
    let [c,y,mgn,k]=m.slice(1).map(Number); // typo guard below
    [c,mgn,y,k]=m.slice(1).map(Number);
    const scale= [c,mgn,y,k].every(n=>n<=1)?1:0.01;
    c*=scale; mgn*=scale; y*=scale; k*=scale;
    return packRgb(255*(1-c)*(1-k),255*(1-mgn)*(1-k),255*(1-y)*(1-k));
  }
  m=/^gray\(\s*([\d.]+)\s*\)$/.exec(v) || /^grey\(\s*([\d.]+)\s*\)$/.exec(v);
  if(m){
    const n=Number(m[1]);
    const g=n<=1?n*255:(n<=15?n*255/15:n);
    return packRgb(g,g,g);
  }
  m=/^hsb\(\s*([\d.]+)\s*,\s*([\d.]+)\s*,\s*([\d.]+)\s*\)$/.exec(v) ||
    /^hsv\(\s*([\d.]+)\s*,\s*([\d.]+)\s*,\s*([\d.]+)\s*\)$/.exec(v);
  if(m){
    let [h,s,b]=m.slice(1).map(Number);
    if(h>1)h/=360; if(s>1)s/=100; if(b>1)b/=100;
    const i=Math.floor(h*6), f=h*6-i, p=b*(1-s), q=b*(1-f*s), t=b*(1-(1-f)*s);
    const rgb=[[b,t,p],[q,b,p],[p,b,t],[p,q,b],[t,p,b],[b,p,q]][i%6];
    return packRgb(rgb[0]*255,rgb[1]*255,rgb[2]*255);
  }
  m=/^hsl\(\s*([\d.]+%?)\s*,\s*([\d.]+%?)\s*,\s*([\d.]+%?)\s*\)$/.exec(v);
  if(m){
    const part=(token, scale)=>{
      const pct=token.endsWith('%');
      const n=Number(pct?token.slice(0,-1):token);
      return pct?n/100:n/scale;
    };
    let h=part(m[1], m[1].endsWith('%')?1:360);
    if(!m[1].endsWith('%') && Number(m[1])<=1) h=Number(m[1]);
    const s=part(m[2], 100);
    const l=part(m[3], 100);
    const hue=(p,q,t)=>{
      if(t<0)t+=1; if(t>1)t-=1;
      if(t<1/6)return p+(q-p)*6*t;
      if(t<1/2)return q;
      if(t<2/3)return p+(q-p)*(2/3-t)*6;
      return p;
    };
    if(s===0)return packRgb(l*255,l*255,l*255);
    const q=l<0.5?l*(1+s):l+s-l*s;
    const p=2*l-q;
    return packRgb(hue(p,q,h+1/3)*255, hue(p,q,h)*255, hue(p,q,h-1/3)*255);
  }
  return null;
}
function textColor(value){
  let v=String(value).trim().toLowerCase().replace(/\s+/g,'');
  if(v.startsWith('-') && !v.includes('!')){
    const inner=parseAtom(v.slice(1));
    if(inner===null)throw Error('Unsupported text color '+value);
    const [r,g,b]=unpack(inner);
    return packRgb(255-r,255-g,255-b);
  }
  const mixfn=/^mix\(([^,]+),([^,]+),([\d.]+)\)$/.exec(v);
  if(mixfn){
    const a=parseAtom(mixfn[1]), b=parseAtom(mixfn[2]), pct=Number(mixfn[3]);
    if(a===null||b===null||!Number.isFinite(pct))throw Error('Unsupported text color '+value);
    return mixRgb(a,b,pct);
  }
  if(v.includes('!')){
    const parts=v.split('!');
    let current=parseAtom(parts[0].replace(/^-/,''));
    if(parts[0].startsWith('-')){
      if(current===null)throw Error('Unsupported text color '+value);
      const [r,g,b]=unpack(current); current=packRgb(255-r,255-g,255-b);
    }
    if(current===null)throw Error('Unsupported text color '+value);
    for(let i=1;i<parts.length;i+=2){
      const pct=Number(parts[i]);
      check(Number.isFinite(pct),'Unsupported text color '+value);
      const other=parts[i+1]?parseAtom(parts[i+1]):0xffffff;
      if(other===null)throw Error('Unsupported text color '+value);
      current=mixRgb(current,other,pct);
    }
    return current;
  }
  const atom=parseAtom(v);
  if(atom===null)throw Error('Unsupported text color '+value);
  return atom;
}
export function defineColor(name, spec){
  namedColors[String(name).toLowerCase()]=textColor(spec);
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
  {key:'reserved53', inherit:false},
  {key:'protrusion', inherit:true},
  {key:'expansion', inherit:true},
  {key:'tracking', inherit:true},
  {key:'extraKern', inherit:true},
  {key:'ligatures', inherit:true},
  {key:'locale', inherit:true},
  {key:'pageColor', inherit:true},
  {key:'showFrame', inherit:true},
  {key:'includeHead', inherit:true},
  {key:'includeFoot', inherit:true},
  {key:'marginPar', inherit:true},
  {key:'opacity', inherit:true},
  {key:'twoside', inherit:true},
  {key:'seriesStep', inherit:false},
  {key:'figureHeight', inherit:false},
  {key:'figureTotalHeight', inherit:false},
  {key:'figureScale', inherit:false},
  {key:'captionMargin', inherit:true},
  {key:'captionAlign', inherit:true},
  {key:'fontset', inherit:true},
  {key:'blend', inherit:true},
  {key:'mask', inherit:false},
  {key:'reverseNotes', inherit:true},
  {key:'showCrop', inherit:true},
  {key:'noMarginPar', inherit:true},
  {key:'microtype', inherit:true},
  {key:'figureWidth', inherit:false},
  {key:'figureHeightPercent', inherit:false},
  {key:'captionStyle', inherit:true},
  {key:'figureOriginAlign', inherit:false},
  {key:'captionFont', inherit:true},
  {key:'authorColumns', inherit:false},
  {key:'authorMinWidth', name:'typiset-author-min-width', min:1, max:512},
  {key:'ruleAbove', name:'typiset-rule-above', min:0, max:16},
  {key:'ruleBelow', name:'typiset-rule-below', min:0, max:16},
  {key:'ruleAboveGap', name:'typiset-rule-above-gap', min:0, max:256},
  {key:'ruleBelowGap', name:'typiset-rule-below-gap', min:0, max:256},
  {key:'smallCaps', inherit:true},
  {key:'runIn', inherit:false},
  {key:'numberPeriod', inherit:false},
  {key:'affiliationNotes', inherit:false},
  {key:'appendixAfterReferences', inherit:false},
  {key:'topFloatLimit', inherit:false},
  {key:'justifyColumns', inherit:false},
  {key:'sequentialColumns', inherit:false},
  {key:'compactMath', inherit:true},
  {key:'minLastLine', inherit:true},
  {key:'minMarginTop', name:'min-margin-top', min:0, max:256},
  {key:'maxMarginTop', name:'max-margin-top', min:0, max:256},
  {key:'minMarginBottom', name:'min-margin-bottom', min:0, max:256},
  {key:'maxMarginBottom', name:'max-margin-bottom', min:0, max:256}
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

const choices = new Map([
  ['typiset-label-display', ['blockLabel','inline','block']],
  ['font-variant-caps', ['smallCaps','normal','small-caps']],
  ['typiset-run-in', ['runIn','none','auto','normal-note']],
  ['typiset-number-suffix', ['numberPeriod','none','period']],
  ['typiset-affiliations', ['affiliationNotes','inline','footnotes']],
  ['typiset-appendix-position', ['appendixAfterReferences','source','after-references']],
  ['typiset-column-align', ['justifyColumns','top','justify']],
  ['column-fill', ['sequentialColumns','balance','auto']],
  ['typiset-math-leading', ['compactMath','normal','compact']]
]);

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
    const value = ['none', 'compact', 'grouped'].indexOf(v);
    if (value >= 0) return {key:'citationRanges',value};
  }
  if (k === 'typiset-bib-order') {
    const value = ['citation', 'author', 'pinyin'].indexOf(v);
    if (value >= 0) return {key:'bibOrder',value};
  }
  if (k === 'typiset-bib-style') {
    const value = bibStyles[v];
    if (Number.isInteger(value) && value >= 0 && value <= 2) return {key:'bibStyle',value};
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
  if (k === 'typiset-label') {
    const literal = /^"([^"\x00-\x1f]*)"$/.exec(v);
    check(literal || v === 'none' || v === 'auto', 'Invalid field label');
    return {key:'fieldLabel',value:literal ? literal[1] : v === 'none' ? '' : null};
  }
  if (k === 'typiset-top-float-limit' && /^(?:auto|[1-9]|[12]\d|3[0-2])$/.test(v))
    return {key:'topFloatLimit',value:v==='auto'?0:Number(v)};
  if (k === 'typiset-author-columns' && /^(?:[1-9]|1[0-2])$/.test(v))
    return {key:'authorColumns',value:Number(v)};
  const choice = choices.get(k);
  if (choice && choice.includes(v, 1))
    return {key:choice[0],value:choice.indexOf(v, 1) - 1};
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
  if (k === 'min-last-line') {
    const percent = Number(v.slice(0,-1));
    check(/^(?:\d+(?:\.\d+)?|\.\d+)%$/.test(v) && percent <= 100, 'Invalid min-last-line percentage');
    return {key:'minLastLine',value:Math.round(percent * 100)};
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
  if (k === 'background-color' || k === 'background' || k === 'typiset-row-color')
    return {key:'background',value:textColor(v)};
  if (k === 'typiset-page-color' || k === 'page-color')
    return {key:'pageColor',value:textColor(v)};
  if (k === 'letter-spacing' || k === 'typiset-tracking') {
    const em = /^(-?\d+(?:\.\d+)?)em$/.exec(v);
    const tenths = em ? Math.round(Math.abs(Number(em[1])) * 1000) : lengthInPoints(v) * 10;
    if (tenths >= 0 && tenths <= 500)
      return k === 'letter-spacing' ? {key:'letterSpacing', value: tenths * 100} : {key:'tracking', value: tenths};
  }
  if (k === 'typiset-protrusion') {
    const value = v === 'none' ? 0 : v === 'auto' ? 350 : Number(v);
    if (value >= 0 && value <= 1000) return {key:'protrusion',value};
  }
  if (k === 'typiset-expansion') {
    const value = v === 'none' ? 0 : v === 'auto' ? 20 : Number(v);
    if (value >= 0 && value <= 40) return {key:'expansion',value};
  }
  if (k === 'typiset-spacing' || k === 'word-spacing') {
    const tenths = v === 'none' ? 0 : v === 'auto' ? 40 : Math.round(lengthInPoints(v) * 10);
    if (tenths >= 0 && tenths <= 120) return {key:'wordSpacing',value: tenths * 100};
  }
  if (k === 'typiset-microtype') {
    const value = ['none','auto','false','true'].indexOf(v);
    if (value >= 0) return {key:'microtype',value: value % 2};
  }
  if (k === 'typiset-kerning') {
    const value = ['auto','extra'].indexOf(v);
    if (value >= 0) return {key:'extraKern',value};
  }
  if (k === 'typiset-ligatures' || k === 'font-variant-ligatures') {
    const value = ['normal','none','no-common-ligatures'].indexOf(v);
    if (value >= 0) return {key:'ligatures',value: value ? 1 : 2};
  }
  if (k === 'typiset-locale' || k === 'lang') {
    const tag = findLocale(v);
    if (tag) return {key:'locale',value:layoutLocales.get(layoutLanguage(tag))};
  }
  if (k === 'typiset-nomarginpar') {
    const value = ['false','true','0','1'].indexOf(v);
    if (value >= 0) return {key:'noMarginPar',value: value % 2};
  }
  if (k === 'typiset-showcrop') {
    const value = ['false','true','0','1'].indexOf(v);
    if (value >= 0) return {key:'showCrop',value: value % 2};
  }
  if (k === 'typiset-showframe' || k === 'showframe') {
    const value = ['false','true','0','1'].indexOf(v);
    if (value >= 0) return {key:'showFrame',value: value % 2};
  }
  if (k === 'typiset-opacity' || k === 'opacity') {
    const n = Number(v);
    const pct = n <= 1 ? Math.round(n * 100) : Math.round(n);
    if (pct >= 0 && pct <= 100) return {key:'opacity',value:pct};
  }
  if (k === 'typiset-twoside') {
    const value = ['false','true'].indexOf(v);
    if (value >= 0) return {key:'twoside',value};
  }
  if (k === 'typiset-reversemp') {
    const value = ['false','true','0','1'].indexOf(v);
    if (value >= 0) return {key:'reverseNotes',value: value % 2};
  }
  if (k === 'typiset-marginpar') {
    const value = lengthInPoints(v);
    if (value >= 0 && value <= 144) return {key:'marginPar',value};
  }
  if (k === 'height' || k === 'typiset-height') {
    const value = lengthInPoints(v);
    if (value >= 1 && value <= 2000) return {key:'figureHeight',value};
  }
  if (k === 'typiset-totalheight' || k === 'totalheight') {
    const value = lengthInPoints(v);
    if (value >= 1 && value <= 2000) return {key:'figureTotalHeight',value};
  }
  if (k === 'typiset-scale' || k === 'scale') {
    const n = Number(v);
    const pct = n <= 4 ? Math.round(n * 100) : Math.round(n);
    if (pct >= 1 && pct <= 400) return {key:'figureScale',value:pct};
  }
  if (k === 'typiset-caption-margin' || k === 'caption-margin') {
    const value = lengthInPoints(v);
    if (value >= 0 && value <= 256) return {key:'captionMargin',value};
  }
  if (k === 'typiset-caption-align' || k === 'caption-align') {
    const value = ['auto','left','center','right','justify'].indexOf(v === 'justified' ? 'justify' : v);
    if (value >= 0) return {key:'captionAlign',value};
  }
  if (k === 'typiset-fontset' || k === 'font-family') {
    const value = ['roman','bold','italic','mono','times','courier','sans','helvetica','arial'].indexOf(v.toLowerCase());
    if (value >= 0) return {key:'fontset',value: value === 4 ? 1 : value === 5 ? 4 : value >= 6 ? 5 : value + 1};
  }
  if (k === 'typiset-mask' || k === 'mask-color') {
    return {key:'mask', value:textColor(v)};
  }
  if (k === 'typiset-blend' || k === 'mix-blend-mode') {
    const value = ['normal','multiply'].indexOf(v);
    if (value >= 0) return {key:'blend',value};
  }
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
  if (k === 'list-style-type') {
    check(['disc','circle','square'].includes(v), 'Unsupported style list-style-type=' + v);
    return {key:'listMarker',value:v};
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
  if(n.panelColumns)style.panelColumns=n.panelColumns;
  // A DSL environment has no physical box of its own. Its immediate rows
  // share span and float settings unless a row explicitly opts out. Do not propagate to
  // inline runs, document sections or unrelated following paragraphs.
  // Footnotes use their own size and indentation. A body ratio scales
  // with the note face. A fixed body step resets to natural leading,
  // including when a media query overrides a previously inherited ratio.
  const note = n.tag==='footnote';
  const inherits = key => {
    if(note && ['size','firstIndent','hangingIndent'].includes(key))return false;
    if (key === 'listMarker') return n.tag === 'li' && n.parent.tag === 'ul';
    if (key === 'transform') return true;
    if (key === 'fieldLabel' || key === 'blockLabel') return false;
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
