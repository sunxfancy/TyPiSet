const hooks = new Map();
function check(ok,msg){if(!ok)throw Error(msg);}
export function style(name,fn){
  check(/^[\w-]+$/.test(name)&&typeof fn==='function'&&!hooks.has(name),'Invalid style hook '+name);
  hooks.set(name,fn);
}
const attr=/^\[([\w:-]+)(?:=(?:"([^"]*)"|'([^']*)'|([\w.:-]+)))?\]/;
function selector(src){
  let score=[0,0,0], path=[];
  for(let token of tokens(src,false)){
    check(token,'Empty selector');
    if(token==='>'){check(path.length&&path.at(-1),src);path.push(null);continue;}
    const tests=[];
    const tag=/^([\w-]+|\*)/.exec(token);
    if(tag){
      if(tag[1]!=='*'){score[2]++;tests.push(n=>n.tag===tag[1]);}
      token=token.slice(tag[0].length);
    }
    while(token){
      const m=/^([#.])([\w-]+)/.exec(token), a=attr.exec(token);
      const nth=/^:nth-(child|of-type)\((\d+|odd|even)\)/.exec(token);
      if(m){
        if(m[1]==='#'){score[0]++;tests.push(n=>n.attrs.id===m[2]);}
        else {score[1]++;tests.push(n=>(n.attrs.class||'').split(/\s+/).includes(m[2]));}
      }else if(a){
        score[1]++;
        const v=a[2]??a[3]??a[4];
        tests.push(n=>Object.hasOwn(n.attrs,a[1])&&(v===undefined||n.attrs[a[1]]===v));
      }else if(nth){
        score[1]++;
        tests.push(n=>{
          const i=nth[1]==='child'?n.index:n.ordinal;
          return nth[2]==='odd'?i%2:nth[2]==='even'?!(i%2):i===Number(nth[2]);
        });
      }else throw Error('Unsupported selector '+src);
      token=token.slice((m||a||nth)[0].length);
    }
    path.push(n=>tests.every(f=>f(n)));
  }
  check(path.at(-1)&&path.length<=64,'Invalid selector '+src);
  // Evaluate each ancestor at most once per selector position. In particular,
  // repeated descendant combinators cannot cause exponential backtracking.
  function matches(n) {
    let i = path.length-1;
    if (!path[i](n)) return false;
    let candidates = [n];
    while (i > 0) {
      const direct = !path[--i];
      if (direct) --i;
      const next = [];
      for (const node of candidates) {
        for (let p = node.parent; p; p = p.parent) {
          if (path[i](p)) next.push(p);
          if (direct) break;
        }
        // Candidates are ordered nearest first and share one ancestor chain.
        if (!direct) break;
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
    else if (!depth && (list ? ch === ',' : ch === '>' || /\s/.test(ch))) {
      const token = source.slice(start, i).trim();
      if (list || token) result.push(token);
      if (!list && ch === '>') result.push(ch);
      start = i + 1;
    }
  }
  check(!quote && !depth, 'Malformed selector ' + source);
  const last = source.slice(start).trim();
  if (last || list) result.push(last);
  return result;
}

function condition(source, outer) {
  const bounds = outer ? [...outer] : [0, 20000, 0, 20000];
  for (const term of source.trim().split(/\s+and\s+/i)) {
    const match = /^\(\s*(?:(min|max)-)?(width|height)\s*:\s*(\d{1,5})pt\s*\)$/i.exec(term);
    check(match && +match[3] <= 20000, 'Unsupported media condition ' + term);
    const [,op,axis,value] = match;
    const i = axis.toLowerCase() === 'width' ? 0 : 2;
    if (op?.toLowerCase() !== 'max') bounds[i] = Math.max(bounds[i], +value);
    if (op?.toLowerCase() !== 'min') bounds[i+1] = Math.min(bounds[i+1], +value);
    check(bounds[i] <= bounds[i+1], 'Contradictory media condition ' + source);
  }
  return bounds;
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
    if (/^@media\s/.test(head)) {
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
      const bounds = stack.at(-1);
      check(key !== 'typiset-js' || !bounds, 'Conditional style hooks are not allowed');
      const decl = key === 'typiset-js' ? {key,value} : declaration(key, value);
      for (const sel of selectors) {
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
function textColor(value){
  const v=String(value).toLowerCase();
  const names={black:0,silver:0xc0c0c0,gray:0x808080,grey:0x808080,white:0xffffff,
    maroon:0x800000,red:0xff0000,purple:0x800080,fuchsia:0xff00ff,green:0x008000,
    lime:0x00ff00,olive:0x808000,yellow:0xffff00,navy:0x000080,blue:0x0000ff,
    teal:0x008080,aqua:0x00ffff,orange:0xffa500,rebeccapurple:0x663399};
  if(Object.hasOwn(names,v))return names[v];
  if(/^#[\da-f]{3}$/.test(v))return parseInt(v.slice(1).replace(/./g,'$&$&'),16);
  if(/^#[\da-f]{6}$/.test(v))return parseInt(v.slice(1),16);
  const rgb=/^rgb\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*\)$/.exec(v);
  if(rgb&&rgb.slice(1).every(c=>+c<256))return rgb.slice(1).reduce((n,c)=>256*n+(+c),0);
  throw Error('Unsupported text color '+value);
}
const properties = ['','size','face','inset','color','firstIndent'];

function declaration(k,v) {
  const num = parseInt(v,10);
  if (k === 'font-weight' && ['normal','bold'].includes(v))
    return {key:'face',value:v === 'bold' ? 2 : 1};
  if (k === 'font-style' && ['italic','normal'].includes(v))
    return {key:'face',value:v === 'italic' ? 3 : 1};
  if (k === 'color') return {key:'color',value:textColor(v)};
  if (k === 'text-indent' && /^(?:0|\d{1,3}pt)$/.test(v) && num <= 100)
    return {key:'firstIndent',value:num};
  if (/^\d{1,3}pt$/.test(v)) {
    if (k === 'font-size' && num >= 6 && num <= 72) return {key:'size',value:num};
    if (k === 'margin-left' && num <= 256) return {key:'inset',value:num};
  }
  throw Error('Unsupported style ' + k + '=' + v);
}

export function compute(n,list) {
  const style = {...n.parent?.style};
  // Preserve the enclosing block offset when flattening structural nodes.
  let pending = [...(n.parent?.pending || [])];
  function apply(rule) {
    const {key,value,bounds} = rule;
    check(!n.inline || (key === 'face' && !bounds), 'Unsupported inline style on ' + n.tag);
    if (bounds) {
      pending.push(rule);
    } else {
      // A stronger unconditional declaration shadows every earlier candidate.
      style[key] = value;
      pending = pending.filter(r => r.key !== key);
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
    for (const [key,value] of Object.entries(result)) apply(declaration(key,value));
  }
  check(pending.length <= 256, 'Too many matched conditions');
  n.style = style;
  n.pending = pending;
}

export function marker(n) {
  const {face=0,size=0,inset=0,color=-1,firstIndent=0} = n.style;
  if (!(size || face || inset || color !== -1 || firstIndent || n.pending.length)) return '';
  const fields = [[size,face,inset,color,firstIndent].join(' ')];
  for (const {bounds,key,value} of n.pending)
    fields.push([...bounds,properties.indexOf(key),value].join(' '));
  return '\x1d' + fields.join(';') + '\t';
}
