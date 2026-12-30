import {heading} from './i18n.mjs';

const ALIAS = {
  r:'R', resistor:'R', c:'C', capacitor:'C', l:'L', inductor:'L',
  v:'V', vsource:'V', i:'I', isource:'I', d:'D', diode:'D', s:'S', switch:'S',
  pot:'pot', potentiometer:'pot', varistor:'varistor', thermistor:'thermistor',
  photoresistor:'photoR', photor:'photoR', ldr:'photoR', rheostat:'rheostat',
  ptc:'thermistor', ntc:'thermistor',
  cpol:'cpol', ecapacitor:'cpol', variablec:'cvar', cvar:'cvar',
  variablel:'lvar', lvar:'lvar',
  zener:'zener', schottky:'schottky', led:'led', photodiode:'photoD', photod:'photoD',
  tunnel:'tunnel', varicap:'varicap', tvs:'tvs',
  battery:'battery', sine:'sine', ac:'sine', square:'square', dc:'V',
  cvsource:'cvsource', cisource:'cisource',
  ammeter:'ammeter', voltmeter:'voltmeter', ohmmeter:'ohmmeter', wattmeter:'wattmeter',
  spring:'spring', damper:'damper', mass:'mass',
  fuse:'fuse', lamp:'lamp', bulb:'lamp', speaker:'speaker', mic:'mic', microphone:'mic',
  buzzer:'buzzer', crystal:'crystal', jumper:'jumper',
  antenna:'antenna', mixer:'mixer', oscillator:'oscillator',
  relay:'relay', motor:'motor', generator:'generator',
  transformer:'transformer', xfmr:'transformer',
  opamp:'opamp', amp:'amp', amplifier:'amp',
  and:'and', or:'or', not:'not', nand:'nand', nor:'nor', xor:'xor', xnor:'xnor', buffer:'buffer',
  dff:'dff', jkff:'jkff', srff:'srff', tff:'tff', latch:'latch',
  mux:'mux', demux:'demux', chip:'chip',
  sevenseg:'sevenseg', display:'sevenseg',
  npn:'npn', pnp:'pnp', nmos:'nmos', pmos:'pmos', njfet:'njfet', pjfet:'pjfet',
  triode:'triode', pentode:'pentode', tube:'triode',
  currarrow:'currarrow', voltarrow:'voltarrow', flowarrow:'currarrow',
  terminal:'terminal', term:'terminal', ocirc:'ocirc', circ:'circ',
  connector:'connector', jack:'connector', plug:'connector',
  block:'block', adc:'adc', dac:'dac', filter:'filter',
  vcc:'vcc', vdd:'vcc', vee:'vee', vss:'vee',
  gnd:'gnd', sgnd:'sgnd', pgnd:'pgnd', cgnd:'gnd'
};

const MULTI = new Set(['npn','pnp','nmos','pmos','njfet','pjfet','triode','pentode',
  'transformer','opamp','amp','and','or','not','nand','nor','xor','xnor','buffer',
  'dff','jkff','srff','tff','latch','mux','demux','chip','sevenseg','relay']);

const GROUND = /^(GND|SGND|PGND|CGND)$/i;
const SUPPLY = /^(VCC|VDD|VEE|VSS)$/i;

function fail(msg){ throw Error(msg); }
function clip(v, lo, hi){ return Math.max(lo, Math.min(hi, Math.round(v))); }
function bytes(s){
  let n=0;
  for(const ch of String(s)){
    const c=ch.codePointAt(0);
    n += c<0x80?1:c<0x800?2:c<0x10000?3:4;
  }
  return n;
}

function cleanLabel(s){
  const t=String(s??'').trim();
  if(!t) fail('Expected a non-empty label');
  if(bytes(t)>128) fail('Label exceeds 128 bytes');
  if(/[|$\x00-\x1f]|\[@/.test(t)) fail('Label contains a reserved character');
  return t;
}

function parseAnns(text){
  const ann={label:'', volt:'', curr:''};
  const rest=text.replace(/\b([vil])=([^\s]+)/g, (_,k,v)=>{
    if(k==='l') ann.label=v; else if(k==='v') ann.volt=v; else ann.curr=v;
    return ' ';
  }).replace(/\s+/g,' ').trim();
  return {rest, ann};
}

function parsePart(raw){
  let s=raw.trim();
  let reverse=false, mirror=false;
  if(/^reverse\b/.test(s)){ reverse=true; s=s.slice(7).trim(); }
  if(/^mirror\b/.test(s)){ mirror=true; s=s.slice(6).trim(); }
  if(/^reverse\b/.test(s)) fail('Use reverse once');
  const {rest, ann}=parseAnns(s);
  if(!rest) fail('Expected a component such as R1 10k or pot P1 10k');
  const bits=rest.split(/\s+/);
  let kindTok=bits.shift();
  let id='';
  const named=/^([A-Za-z]+)(\d*)$/.exec(kindTok);
  if(!named) fail('Expected a component such as R1 10k or pot P1 10k');
  let kind=ALIAS[named[1].toLowerCase()];
  if(!kind && named[1].length===1) kind=ALIAS[named[1].toLowerCase()];
  if(!kind) fail('Unknown component '+kindTok);
  id=named[2]||'';
  let designator=kindTok;
  if(!id && bits[0] && /^[A-Za-z][A-Za-z0-9]*$/.test(bits[0]) && !ALIAS[bits[0].toLowerCase()] &&
     !/^(open|closed|push|spdt|toggle|at)$/.test(bits[0])){
    designator=bits.shift();
    id=designator.replace(/^[A-Za-z]+/,'')||designator;
  }
  const value=bits.join(' ');
  if(kind==='S' && value && !/^(open|closed|push|spdt|toggle)$/.test(value))
    fail('Switch state is open, closed, push, spdt or toggle');
  if((kind==='S'||kind==='switch') && !value) fail('Switch state is open or closed');
  const shown=ann.label || [designator, value].filter(Boolean).join(' ');
  return {kind, id:designator, value, reverse, mirror,
          label:cleanLabel(shown), volt:ann.volt, curr:ann.curr, multi:MULTI.has(kind)};
}

function looksExtended(body){
  if(/\b(style|size|place|wire|sub|end|bus|cross)\b/.test(body)) return true;
  if(/(?:^|\s)[vil]=/.test(body)) return true;
  if(/\b(pot|varistor|thermistor|photoresistor|photoR|rheostat|cpol|cvar|lvar|zener|schottky|led|photodiode|tunnel|varicap|tvs|battery|sine|square|cvsource|cisource|ammeter|voltmeter|ohmmeter|wattmeter|npn|pnp|nmos|pmos|njfet|pjfet|opamp|amp|and|or|nand|nor|xor|xnor|not|buffer|mux|demux|chip|sevenseg|transformer|antenna|relay|motor|generator|fuse|lamp|spring|damper|mass|speaker|mic|crystal|terminal|ocirc|connector|block|filter|mixer|oscillator|dff|jkff|srff|tff|latch|triode|pentode|currarrow|voltarrow)\b/i.test(body))
    return true;
  if(/\b(VCC|VEE|VDD|VSS|SGND)\b/.test(body)) return true;
  if(/\bS\d*\s+(push|spdt|toggle)\b/.test(body)) return true;
    if(/\b[A-Za-z][A-Za-z0-9]*\.[A-Za-z+-]+\b/.test(body)) return true;
  return false;
}

function legacyParse({title,body,reference,form,locale}, n){
  if(form==='line'){body=title;title='';}
  const rows=body.trim().split(/\n+/).map(s=>s.split('--').map(x=>x.trim()));
  const main=rows.shift(), nets=new Map(), parts=new Set(), d=[];
  function component(s){
    const reverse=/^reverse\s+/.test(s);
    const label=s.replace(/^reverse\s+/,'');
    const m=/^([RCLVDIS]\d*)\s+(.+)$/.exec(label);
    if(!m)throw Error('Expected R1 10k, C1 100nF, L1 1mH, V1 5V, I1 2A, D1 Si or S1 open');
    if(m[1][0]==='S' && !/^(open|closed)$/.test(m[2]))throw Error('Switch state is open or closed');
    if(reverse && !/^[VDI]/.test(m[1]))throw Error('Only V, I and D support reverse');
    if(m[1].length>1&&parts.has(m[1]))throw Error('Duplicate component '+m[1]);
    parts.add(m[1]);
    return {type:m[1][0],label,reverse};
  }
  if(main.length<3||main.length%2!==1)throw Error('Expected IN -- R1 10k -- OUT');
  if(main.at(-1)==='GND'){
    rows.unshift(main.slice(-3));
    main.splice(-2);
  }
  const rail=[];
  main.forEach((v,i)=>{
    if(i%2){rail.at(-1).next=component(v);return;}
    if(!v||nets.has(v)||v==='GND')throw Error('Invalid or duplicate rail node '+v);
    const net={name:v,branches:[]};
    nets.set(v,net);rail.push(net);
  });
  for(const row of rows){
    if(row.length!==3||!nets.has(row[0])||row[2]!=='GND')
      throw Error('Expected rail node -- component -- GND');
    nets.get(row[0]).branches.push(component(row[1]));
  }
  let count=0;
  for(const net of rail){net.slot=count;count+=Math.max(1,net.branches.length);}
  if(count>5)throw Error('Use up to five rail and branch positions');
  const x=i=>count===1?200:Math.round(58+306*i/(count-1)), y=46;
  const line=(...args)=>d.push(['line',...args]);
  function symbol(part,a,b,c,e){
    const vertical=a===c, mid=Math.round(vertical?(b+e)/2:(a+c)/2);
    const point=(p,q)=>vertical?[a+q,mid+p]:[mid+p,b+q];
    const stroke=(p,q,r,s)=>line(...point(p,q),...point(r,s));
    const half={C:3,R:18,L:18,D:9,V:14,I:14,S:12}[part.type];
    const dir=part.reverse?-1:1;
    line(a,b,...point(-half,0));line(...point(half,0),c,e);
    if(part.type==='C'){
      for(const p of [-3,3])stroke(p,-10,p,10);
    }else if(part.type==='D'){
      const cathode=dir*half;
      stroke(-cathode,-10,-cathode,10);
      for(const q of [-10,10])stroke(-cathode,q,cathode,0);
      stroke(cathode,-10,cathode,10);
    }else if(part.type==='S'){
      stroke(-12,0,-5,0);
      stroke(5,0,12,0);
      const [x0,y0]=point(-5,0), [x1,y1]=point(5,0);
      d.push(['fill',x0-2,y0-2,x0+2,y0+2],['fill',x1-2,y1-2,x1+2,y1+2]);
      if(part.label.endsWith('closed'))stroke(-5,4,5,4);
      else stroke(-5,0,7,-8);
    }else if(part.type==='I'){
      const ring=[[14,0],[13,5],[10,10],[5,13],[0,14],[-5,13],[-10,10],[-13,5],
                  [-14,0],[-13,-5],[-10,-10],[-5,-13],[0,-14],[5,-13],[10,-10],[13,-5]];
      ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
      stroke(-8*dir,0,6*dir,0);
      stroke(6*dir,0,1*dir,-4);
      stroke(6*dir,0,1*dir,4);
    }else if(part.type==='V'){
      const ring=[[14,0],[13,5],[10,10],[5,13],[0,14],[-5,13],[-10,10],[-13,5],
                  [-14,0],[-13,-5],[-10,-10],[-5,-13],[0,-14],[5,-13],[10,-10],[13,-5]];
      ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
      for(const sign of [1,-1]){
        const [u,v]=point(-6*sign*dir,0);
        line(u-4,v,u+4,v);
        if(sign===1)line(u,v-4,u,v+4);
      }
    }else if(part.type==='R'){
      for(const q of [-5,5])stroke(-18,q,18,q);
      for(const p of [-18,18])stroke(p,-5,p,5);
    }else{
      for(let i=-18;i<18;i+=9){
        stroke(i,0,i+2,-6);stroke(i+2,-6,i+7,-6);stroke(i+7,-6,i+9,0);
      }
    }
    d.push(vertical?['text',a-37,mid,38,part.label]:
                    ['text',mid,b-(part.type==='V'||part.type==='I'?20:17),c-a-4,part.label]);
  }
  rail.forEach((net,i)=>{
    const start=x(net.slot), end=x(net.slot+Math.max(0,net.branches.length-1));
    d.push(['text',start,10,68,net.name]);
    if(end!==start)line(start,y,end,y);
    if(net.next)symbol(net.next,end,y,x(rail[i+1].slot),y);
    net.branches.forEach((part,j)=>{
      const u=x(net.slot+j);
      symbol(part,u,y,u,130);
      for(let k=0;k<3;k++)line(u-11+k*4,130+k*4,u+11-k*4,130+k*4);
      d.push(['fill',u-2,y-2,u+2,y+2]);
    });
    if(!net.branches.length)d.push(['fill',start-2,y-2,start+2,y+2]);
  });
  return [n.heading(heading(locale,reference,title)),n.drawing(400,rows.length?148:64,d)];
}

function extendedParse({title,body,reference,form,locale}, n){
  if(form==='line'){body=title;title='';}
  const lines=body.trim().split(/\n+/).map(s=>s.trim()).filter(Boolean);
  if(!lines.length) fail('Expected a circuit path, place or wire');
  let style='european', size='normal';
  const paths=[], places=[], buses=[], crosses=[], subs=[];
  let sub=null;
  function parsePath(line){
    const raw=line.replace(/^wire\s+/,'');
    if(!raw.includes('--')) fail('Expected node -- part -- node, place, bus or cross');
    const segs=raw.split('--').map(s=>s.trim());
    if(segs.length===2){
      if(!segs[0]||!segs[1]||!/^[\w.+-]+$/.test(segs[0])||!/^[\w.+-]+$/.test(segs[1]))
        fail('Expected node -- node for a plain wire');
      return {nodes:segs, parts:[null]};
    }
    if(segs.length<3 || segs.length%2!==1) fail('Expected IN -- R1 10k -- OUT');
    const nodes=[], parts=[];
    for(let i=0;i<segs.length;i++){
      if(i%2===0){
        if(!segs[i] || !/^[\w.+-]+$/.test(segs[i])) fail('Invalid node '+segs[i]);
        nodes.push(segs[i]);
      }else parts.push(parsePart(segs[i]));
    }
    return {nodes, parts};
  }
  for(const line of lines){
    const st=/^style\s+(european|american)$/.exec(line);
    if(st){ style=st[1]; continue; }
    const sz=/^size\s+(small|normal|large)$/.exec(line);
    if(sz){ size=sz[1]; continue; }
    const sb=/^sub\s+(.{1,40})$/.exec(line);
    if(sb){
      if(sub) fail('Close the current subcircuit first');
      sub={name:cleanLabel(sb[1]), items:[]};
      continue;
    }
    if(line==='end'){
      if(!sub) fail('end without an open subcircuit');
      subs.push(sub); sub=null; continue;
    }
    const pl=/^place\s+(.+?)\s+at\s+(\d{1,4})(?:\s*,\s*|\s+)(\d{1,4})(?:\s+(.*))?$/.exec(line);
    if(pl){
      const extra=pl[4]||'';
      const part=parsePart(pl[1]);
      const more=parseAnns(extra);
      if(more.ann.label) part.label=cleanLabel(more.ann.label);
      if(more.ann.volt) part.volt=more.ann.volt;
      if(more.ann.curr) part.curr=more.ann.curr;
      if(more.rest) part.value=more.rest;
      if(/\breverse\b/.test(extra)) part.reverse=true;
      if(/\bmirror\b/.test(extra)) part.mirror=true;
      (sub?sub.items:places).push({part, x:+pl[2], y:+pl[3]});
      continue;
    }
    const bu=/^bus\s+(\S+)\s+(\d{1,2})\s+from\s+(\S+)\s+to\s+(\S+)$/.exec(line);
    if(bu){ buses.push({name:cleanLabel(bu[1]), width:+bu[2], from:bu[3], to:bu[4]}); continue; }
    const cr=/^cross\s+(\d{1,4})(?:\s*,\s*|\s+)(\d{1,4})$/.exec(line);
    if(cr){ crosses.push({x:+cr[1], y:+cr[2]}); continue; }
    (sub?sub.items:paths).push(parsePath(line));
  }
  if(sub) fail('Missing end for subcircuit '+sub.name);

  const W=400, scale=size==='small'?0.68:size==='large'?1.38:1;
  const sc=v=>Math.round(v*scale);
  const d=[];
  const push=(op)=>{ if(d.length>=512) fail('Drawing exceeds 512 items'); d.push(op); };
  const X=v=>clip(v,0,W), Y=v=>clip(v,0,2000);
  const upright=[];
  const flat=[];
  const line=(x1,y1,x2,y2)=>{
    if(Math.abs(x1-x2)<2 && Math.abs(y1-y2)>8)
      upright.push({x:(x1+x2)/2, y1:Math.min(y1,y2), y2:Math.max(y1,y2)});
    if(Math.abs(y1-y2)<2 && Math.abs(x1-x2)>8)
      flat.push({y:(y1+y2)/2, x1:Math.min(x1,x2), x2:Math.max(x1,x2)});
    push(['line',X(x1),Y(y1),X(x2),Y(y2)]);
  };
  const text=(x,y,w,s)=>push(['text',X(x),Y(y),Math.max(8,clip(w,8,W)),cleanLabel(s)]);
  const fill=(x1,y1,x2,y2)=>push(['fill',X(Math.min(x1,x2)),Y(Math.min(y1,y2)),X(Math.max(x1,x2)),Y(Math.max(y1,y2))]);
  const box=(x1,y1,x2,y2)=>push(['box',X(Math.min(x1,x2)),Y(Math.min(y1,y2)),X(Math.max(x1,x2)),Y(Math.max(y1,y2))]);
  function wire(x1,y1,x2,y2){
    x1=X(x1); y1=Y(y1); x2=X(x2); y2=Y(y2);
    if(x1===x2 || y1===y2) line(x1,y1,x2,y2);
    else { line(x1,y1,x2,y1); line(x2,y1,x2,y2); }
  }

  const nets=new Map();
  const terminals=[];
  const nodeLabels=[];
  function setNet(name,x,y){
    nets.set(name,{name,x,y});
    return nets.get(name);
  }
  function known(name){ return nets.get(name); }

  const ring=[];
  for(let i=0;i<16;i++){
    const a=i*Math.PI/8;
    ring.push([Math.round(14*scale*Math.cos(a)), Math.round(14*scale*Math.sin(a))]);
  }
  function ringAt(cx, cy, rad){
    const pts=[];
    for(let i=0;i<12;i++){
      const a=i*Math.PI/6;
      pts.push([Math.round(cx+rad*Math.cos(a)), Math.round(cy+rad*Math.sin(a))]);
    }
    for(let i=0;i<pts.length;i++) line(...pts[i], ...pts[(i+1)%pts.length]);
  }

  function pinsFor(kind){
    if(kind==='npn'||kind==='pnp') return {b:[-22,0], c:[12,-20], e:[12,20]};
    if(kind==='nmos'||kind==='pmos'||kind==='njfet'||kind==='pjfet') return {g:[-22,0], d:[12,-20], s:[12,20]};
    if(kind==='triode'||kind==='pentode') return {g:[-20,10], a:[0,-22], k:[0,22]};
    if(kind==='opamp'||kind==='amp') return {'+':[-22,-10], '-':[-22,10], out:[22,0]};
    if(kind==='not'||kind==='buffer') return {in:[-22,0], out:[22,0]};
    if(kind==='and'||kind==='nand') return {a:[-22,-8], b:[-22,8], y:[22,0]};
    if(kind==='or'||kind==='nor'||kind==='xor'||kind==='xnor') return {a:[-24,-14], b:[-24,14], y:[22,0]};
    if(kind==='dff'||kind==='tff'||kind==='latch') return {d:[-22,-8], clk:[-22,8], q:[22,0]};
    if(kind==='jkff'||kind==='srff') return {j:[-22,-10], k:[-22,10], q:[22,0]};
    if(kind==='mux'||kind==='demux') return {a:[-22,-10], b:[-22,10], s:[0,24], y:[22,0]};
    if(kind==='transformer') return {p1:[-22,-12], p2:[-22,12], s1:[22,-12], s2:[22,12]};
    if(kind==='relay') return {coil:[-22,0], a:[22,-10], b:[22,10]};
    if(kind==='chip') return {p1:[-24,-8], p2:[-24,8], p3:[24,-8], p4:[24,8]};
    if(kind==='sevenseg') return {in:[-22,0], out:[22,0]};
    return {};
  }

  function device(part, x, y){
    const k=part.kind, m=part.mirror?-1:1, r=part.reverse?-1:1;
    const P=(dx,dy)=>[x+dx*m, y+dy*r];
    const S=(a,b,c,e)=>line(...P(a,b),...P(c,e));
    if(k==='npn'||k==='pnp'){
      S(-22,0,-8,0); S(-8,-16,-8,16); S(-8,-8,12,-20); S(-8,8,12,20);
      S(12,-20,12,-28); S(12,20,12,28);
      if(k==='npn'){ S(12,20,5,14); S(12,20,10,12); }
      else { S(-8,8,-2,14); S(-8,8,-4,4); }
    }else if(['nmos','pmos','njfet','pjfet'].includes(k)){
      S(-22,0,-10,0); S(-10,-16,-10,16); S(-5,-16,-5,16);
      S(-5,-12,12,-20); S(-5,12,12,20); S(-5,0,12,0);
      S(12,-20,12,-28); S(12,20,12,28);
      if(k==='pmos'||k==='pjfet'){ S(-10,0,-15,-4); S(-10,0,-15,4); }
    }else if(k==='triode'||k==='pentode'){
      for(let i=0;i<16;i++) line(x+ring[i][0], y+ring[i][1], x+ring[(i+1)%16][0], y+ring[(i+1)%16][1]);
      S(0,-22,0,-10); S(-10,-10,10,-10); S(-12,8,12,8); S(0,14,0,22);
      if(k==='pentode'){ S(-10,-2,10,-2); S(-10,3,10,3); }
    }else if(k==='opamp'||k==='amp'){
      S(-18,-18,-18,18); S(-18,-18,18,0); S(-18,18,18,0);
      text(x-8,y-8,10,'+'); text(x-8,y+10,10,'-');
    }else if(['and','nand','or','nor','xor','xnor','not','buffer'].includes(k)){
      if(k==='and'||k==='nand'){
        S(-16,-14,-16,14); S(-16,-14,-2,-14); S(-16,14,-2,14);
        S(-2,-14,8,-10); S(8,-10,14,0); S(14,0,8,10); S(8,10,-2,14);
      }else if(k==='not'||k==='buffer'){
        S(-14,-12,-14,12); S(-14,-12,12,0); S(-14,12,12,0);
      }else{
        S(-16,-14,-8,0); S(-16,14,-8,0);
        S(-10,-14,6,-10); S(6,-10,14,0); S(14,0,6,10); S(6,10,-10,14);
        if(k==='xor'||k==='xnor'){ S(-20,-14,-12,0); S(-20,14,-12,0); }
      }
      if(k==='nand'||k==='nor'||k==='xnor'||k==='not') fill(...P(15,-3), ...P(21,3));
    }else if(['dff','jkff','srff','tff','latch'].includes(k)){
      box(x-16,y-18,x+16,y+18);
      text(x-6,y-8,16, k==='jkff'?'J':k==='srff'?'S':k==='tff'?'T':'D');
      text(x+8,y,12,'Q');
      S(-16,8,-10,8); S(-10,8,-13,4); S(-10,8,-13,12);
      S(-22,-8,-16,-8); S(-22,8,-16,8); S(16,0,22,0);
    }else if(k==='mux'||k==='demux'){
      S(-14,-16,-14,16); S(-14,-16,12,-8); S(-14,16,12,8); S(12,-8,12,8);
      text(x-1,y,22,k==='mux'?'MUX':'DMX');
    }else if(k==='transformer'){
      for(let i=-12;i<=6;i+=6){ S(-10,i,-10,i+3); S(-10,i+3,-3,i+3); S(-3,i+3,-3,i+6); }
      for(let i=-12;i<=6;i+=6){ S(10,i,10,i+3); S(10,i+3,3,i+3); S(3,i+3,3,i+6); }
      S(-1,-16,-1,16); S(1,-16,1,16);
      S(-22,-12,-10,-12); S(-22,12,-10,12); S(10,-12,22,-12); S(10,12,22,12);
    }else if(k==='relay'){
      box(x-16,y-8,x-2,y+8); S(6,-10,16,-10); S(6,10,16,10); S(6,-10,14,6);
    }else if(k==='chip'){
      box(x-18,y-16,x+18,y+16); text(x,y,32, part.value||part.id||'IC');
      S(-24,-8,-18,-8); S(-24,8,-18,8); S(18,-8,24,-8); S(18,8,24,8);
    }else if(k==='sevenseg'){
      const digit=String(part.value||'8');
      const on={
        '0':'abcdef','1':'bc','2':'abged','3':'abgcd','4':'fgbc','5':'afgcd',
        '6':'afgedc','7':'abc','8':'abcdefg','9':'abcfgd'
      }[digit]||'abcdefg';
      box(x-14,y-22,x+14,y+22);
      const seg={
        a:[x-8,y-16,x+8,y-16], b:[x+8,y-15,x+8,y-1], c:[x+8,y+1,x+8,y+15],
        d:[x-8,y+16,x+8,y+16], e:[x-8,y+1,x-8,y+15], f:[x-8,y-15,x-8,y-1],
        g:[x-8,y,x+8,y]
      };
      for(const [name,pts] of Object.entries(seg)){
        if(!on.includes(name)) continue;
        line(...pts);
        if(name==='a'||name==='d'||name==='g') line(pts[0],pts[1]+1,pts[2],pts[3]+1);
        else line(pts[0]+1,pts[1],pts[2]+1,pts[3]);
      }
    }else{
      bipole(part, x-sc(28), y, x+sc(28), y);
      return;
    }
    const pins=pinsFor(k);
    const below=Object.values(pins).some(off=>off[1]>=16 && Math.abs(off[0])<8);
    if(below) text(x, Math.max(12, y-28), 52, part.label);
    else text(x, y+(k==='sevenseg'?36:30), 52, part.label);
    part.pins={};
    for(const [name,off] of Object.entries(pins)){
      const [px,py]=P(off[0],off[1]);
      part.pins[name]={x:px,y:py};
      setNet((part.id||part.label)+'.'+name, px, py);
      const [ax,ay]=attachPoint(k, off[0], off[1], m, r);
      line(px, py, x+ax, y+ay);
    }
  }

  function attachPoint(kind, dx, dy, m, r){
    const sx=dx<0?-1:dx>0?1:0, sy=dy<0?-1:dy>0?1:0;
    if(kind==='and'||kind==='nand') return [sx*(dx<0?16:14)*m, dy*r];
    if(kind==='or'||kind==='nor') return [sx*16*m, dy*r];
    if(kind==='xor'||kind==='xnor') return [sx*20*m, dy*r];
    if(kind==='mux'||kind==='demux'){
      if(dy>0) return [0, 12*r];
      return [sx*14*m, dy*r];
    }
    if(kind==='sevenseg') return [sx*14*m, 0];
    if(kind==='chip') return [sx*18*m, dy*r];
    if(['dff','jkff','srff','tff','latch'].includes(kind)) return [sx*16*m, dy*r];
    if(kind==='opamp'||kind==='amp') return [sx*18*m, dy*r];
    if(kind==='not'||kind==='buffer') return [sx*14*m, 0];
    if(Math.abs(dx)>=Math.abs(dy)) return [(dx<0?dx+8:dx-8)*m, dy*r];
    return [dx*m, (dy<0?dy+8:dy-8)*r];
  }

  function bipole(part, a, b, c, e){
    if(!part){ wire(a,b,c,e); return; }
    if(part.multi){
      const mx=Math.round((a+c)/2), my=Math.round((b+e)/2);
      device(part, mx, my);
      wire(a,b,mx,my); wire(mx,my,c,e);
      return;
    }
    const vertical=Math.abs(a-c)<2;
    if(!vertical && Math.abs(b-e)>=2){
      wire(a,b,c,e);
      return;
    }
    const mid=Math.round(vertical?(b+e)/2:(a+c)/2);
    const along=part.reverse?-1:1, across=part.mirror?-1:1;
    const point=(p,q)=>{
      p=sc(p); q=sc(q);
      return vertical?[a+q*across, mid+p*along]:[mid+p*along, b+q*across];
    };
    const stroke=(p,q,r,s)=>line(...point(p,q),...point(r,s));
    const hub=()=>point(0,0);
    const ringStroke=()=>ring.forEach((p,i)=>line(hub()[0]+p[0], hub()[1]+p[1],
      hub()[0]+ring[(i+1)%ring.length][0], hub()[1]+ring[(i+1)%ring.length][1]));
    const k=part.kind;
    let leadL=16, leadR=16;
    if(k==='C'||k==='cvar'){ leadL=3; leadR=3; }
    else if(k==='cpol'){ leadL=3; leadR=11; }
    else if(['D','zener','schottky','led','photoD','varicap','tvs'].includes(k)){ leadL=10; leadR=k==='varicap'?12:10; }
    else if(k==='tunnel'){ leadL=13; leadR=10; }
    line(a,b,...point(-leadL,0)); line(...point(leadR,0),c,e);
    if(k==='C'||k==='cvar'||k==='cpol'){
      stroke(-3,-12,-3,12);
      if(k==='cpol'){
        stroke(4,-12,4,12); stroke(7,-8,7,8); stroke(7,-8,11,-4); stroke(7,8,11,4);
        text(...point(-10,-2), 10, '+');
      }else stroke(3,-12,3,12);
      if(k==='cvar'){ stroke(-10,10,10,-10); stroke(10,-10,5,-10); stroke(10,-10,10,-5); }
    }else if(k==='L'||k==='lvar'){
      for(const i of [-16,-8,0,8]){
        stroke(i,0,i+2,-7); stroke(i+2,-7,i+6,-7); stroke(i+6,-7,i+8,0);
      }
      if(k==='lvar'){ stroke(-10,10,10,-10); stroke(10,-10,5,-10); stroke(10,-10,10,-5); }
    }else if(k==='R'||k==='pot'||k==='varistor'||k==='thermistor'||k==='photoR'||k==='rheostat'){
      if(style==='american' && (k==='R'||k==='pot'||k==='rheostat')){
        stroke(-16,0,-12,-7); stroke(-12,-7,-6,7); stroke(-6,7,0,-7); stroke(0,-7,6,7); stroke(6,7,12,-7); stroke(12,-7,16,0);
      }else{
        for(const q of [-6,6]) stroke(-16,q,16,q);
        for(const p of [-16,16]) stroke(p,-6,p,6);
      }
      if(k==='pot'){ stroke(0,-18,0,-6); stroke(-6,-18,6,-18); stroke(0,-18,4,-14); stroke(0,-18,-3,-14); }
      if(k==='rheostat'){ stroke(-10,12,10,-12); stroke(10,-12,5,-10); }
      if(k==='varistor') text(...point(0,-18), 16, 'U');
      if(k==='thermistor'){ stroke(-12,12,12,12); text(...point(14,12), 10, 't'); }
      if(k==='photoR'){ stroke(-8,-14,-3,-19); stroke(8,-14,3,-19); }
    }else if(['D','zener','schottky','led','photoD','tunnel','varicap','tvs'].includes(k)){
      stroke(-10,-11,-10,11);
      for(const q of [-11,11]) stroke(-10,q,10,0);
      if(k==='zener'){ stroke(10,-11,10,11); stroke(10,-11,14,-11); stroke(10,11,6,11); }
      else if(k==='schottky'){ stroke(10,-11,10,11); stroke(10,-11,6,-6); stroke(10,11,14,6); }
      else if(k==='tvs'){ stroke(10,-11,10,11); stroke(10,-11,14,-11); stroke(10,11,6,11); }
      else if(k==='varicap'){ stroke(8,-11,8,11); stroke(12,-11,12,11); }
      else stroke(10,-11,10,11);
      if(k==='led'){ stroke(2,-14,8,-20); stroke(7,-12,13,-18); }
      if(k==='photoD'){ stroke(8,-20,2,-14); stroke(13,-18,7,-12); }
      if(k==='tunnel'){ stroke(-13,-11,-13,11); stroke(-13,-11,-9,-11); stroke(-13,11,-9,11); }
    }else if(k==='S'||k==='switch'){
      stroke(-12,0,-5,0); stroke(5,0,12,0);
      const [x0,y0]=point(-5,0), [x1,y1]=point(5,0);
      fill(x0-2,y0-2,x0+2,y0+2); fill(x1-2,y1-2,x1+2,y1+2);
      const st=part.value||'open';
      if(st==='closed') stroke(-5,0,5,0);
      else if(st==='push'){ stroke(-5,0,5,0); stroke(0,-9,0,0); stroke(-5,-9,5,-9); }
      else if(st==='spdt'){ stroke(-5,0,6,-9); stroke(8,7,12,7); }
      else if(st==='toggle'){ stroke(-5,0,7,-8); stroke(7,-8,11,-8); }
      else stroke(-5,0,8,-9);
    }else if(['V','I','battery','sine','square','cvsource','cisource'].includes(k)){
      if(k==='battery'){
        stroke(-5,-14,-5,14); stroke(2,-8,2,8); stroke(6,-14,6,14);
        stroke(-16,0,-5,0); stroke(6,0,16,0);
        text(...point(-10,-10), 10, '+');
      }else{
        ringStroke();
        if(k==='I'||k==='cisource'){ stroke(-8,0,6,0); stroke(6,0,1,-4); stroke(6,0,1,4); }
        else if(k==='sine'){ stroke(-8,0,-4,-5); stroke(-4,-5,0,0); stroke(0,0,4,5); stroke(4,5,8,0); }
        else if(k==='square'){ stroke(-8,5,-8,-5); stroke(-8,-5,0,-5); stroke(0,-5,0,5); stroke(0,5,8,5); }
        else {
          stroke(-8,-4,-8,4); stroke(-12,0,-4,0);
          stroke(6,-4,6,4);
        }
      }
      if(k==='cvsource'||k==='cisource') stroke(-11,-11,11,11);
    }else if(['ammeter','voltmeter','ohmmeter','wattmeter'].includes(k)){
      ringStroke();
      text(...point(0,1), 18, k==='ammeter'?'A':k==='voltmeter'?'V':k==='ohmmeter'?'R':'W');
    }else if(k==='spring'){
      stroke(-16,0,-14,0);
      for(const i of [-14,-8,-2,4]){
        stroke(i,0,i+1,-8); stroke(i+1,-8,i+3,-8); stroke(i+3,-8,i+4,0);
        stroke(i+4,0,i+5,8); stroke(i+5,8,i+6,8); stroke(i+6,8,i+6,0);
      }
      stroke(10,0,16,0);
    }else if(k==='damper'){
      stroke(-16,0,-8,0); stroke(-8,-8,-8,8); stroke(-8,-8,6,-8); stroke(-8,8,6,8); stroke(6,-8,6,8); stroke(6,0,16,0);
    }else if(k==='mass'){
      stroke(-12,-9,12,-9); stroke(12,-9,12,9); stroke(12,9,-12,9); stroke(-12,9,-12,-9);
    }else if(k==='fuse'){
      for(const q of [-5,5]) stroke(-14,q,14,q);
      stroke(-14,-5,-14,5); stroke(14,-5,14,5); stroke(-8,0,8,0);
    }else if(k==='lamp'){
      ringStroke();
      stroke(-7,-7,7,7); stroke(-7,7,7,-7);
    }else if(k==='speaker'||k==='buzzer'){
      stroke(-10,-6,-10,6); stroke(-10,-6,-2,-11); stroke(-10,6,-2,11); stroke(-2,-11,-2,11); stroke(3,-5,9,-10); stroke(3,5,9,10);
    }else if(k==='mic'){
      ringStroke();
      stroke(0,14,0,20);
    }else if(k==='crystal'){
      stroke(-5,-11,-5,11); stroke(5,-11,5,11);
      stroke(-11,-7,11,-7); stroke(11,-7,11,7); stroke(11,7,-11,7); stroke(-11,7,-11,-7);
    }else if(k==='antenna'){
      stroke(0,12,0,-2); stroke(-12,-2,12,-2); stroke(-10,-2,0,-16); stroke(10,-2,0,-16);
    }else if(k==='motor'||k==='generator'){
      ringStroke();
      text(...point(0,1), 14, k==='motor'?'M':'G');
    }else if(k==='currarrow'||k==='voltarrow'){
      stroke(-12,0,8,0); stroke(8,0,2,-5); stroke(8,0,2,5);
      if(k==='voltarrow') stroke(-4,-8,-4,8);
    }else if(k==='terminal'||k==='ocirc'||k==='circ'){
      const [cx,cy]=point(0,0);
      if(k==='circ'||k==='terminal') fill(cx-3,cy-3,cx+3,cy+3);
      ringAt(cx, cy, sc(k==='terminal'?5:6));
    }else if(k==='connector'){
      stroke(-9,-7,7,-7); stroke(-9,7,7,7); stroke(-9,-7,-9,7); stroke(3,-7,9,0); stroke(3,7,9,0);
      stroke(-12,-3,-9,-3); stroke(-12,3,-9,3);
    }else if(k==='block'||k==='adc'||k==='dac'||k==='filter'||k==='mixer'||k==='oscillator'){
      stroke(-14,-11,14,-11); stroke(14,-11,14,11); stroke(14,11,-14,11); stroke(-14,11,-14,-11);
      text(...point(0,1), 26, k==='block'?(part.value||'H'):k);
    }else if(k==='jumper'){
      stroke(-12,0,12,0);
    }else{
      for(const q of [-6,6]) stroke(-16,q,16,q);
      for(const p of [-16,16]) stroke(p,-6,p,6);
    }
    if(vertical) text(a-42, mid, 40, part.label);
    else text(mid, b-sc(24), Math.max(36, Math.abs(c-a)-8), part.label);
    if(part.volt){
      if(vertical) text(a+34, mid-18, 32, part.volt);
      else {
        text(mid-28, b+sc(26), 36, part.volt);
        line(mid-40, b+sc(34), mid-16, b+sc(34));
        line(mid-16, b+sc(34), mid-21, b+sc(31));
        line(mid-16, b+sc(34), mid-21, b+sc(37));
      }
    }
    if(part.curr){
      if(vertical) text(a+34, mid+18, 32, part.curr);
      else {
        text(mid+36, b+sc(26), 36, part.curr);
        line(mid+16, b+sc(34), mid+40, b+sc(34));
        line(mid+40, b+sc(34), mid+35, b+sc(31));
        line(mid+40, b+sc(34), mid+35, b+sc(37));
      }
    }
  }

  function groundAt(x,y,kind){
    if(kind==='sgnd'){
      line(x,y,x,y+8); line(x-10,y+8,x+10,y+8);
      line(x-10,y+8,x,y+16); line(x+10,y+8,x,y+16);
    }else if(kind==='pgnd'){
      line(x,y,x,y+8); box(x-8,y+8,x+8,y+16);
    }else {
      line(x-12,y,x+12,y); line(x-8,y+4,x+8,y+4); line(x-4,y+8,x+4,y+8);
    }
  }
  function supplyAt(x,y,name){
    const up=/^(VCC|VDD)$/i.test(name);
    if(up){ line(x,y,x,Math.max(18,y-14)); line(x-11,Math.max(18,y-14),x+11,Math.max(18,y-14)); text(Math.min(W-20,x+36), Math.max(12,y-28),36,name.toUpperCase()); }
    else { line(x,y,x,y+10); line(x-11,y+10,x+11,y+10); line(x-6,y+14,x+6,y+14); text(x,y+26,36,name.toUpperCase()); }
  }

  function isTerm(name){ return GROUND.test(name)||SUPPLY.test(name); }

  function placeDevices(list){
    for(const item of list){
      if(!item.part) continue;
      if(item.x>W-12||item.y>1900) fail('Place coordinates outside the canvas');
      device(item.part, item.x, item.y);
    }
  }

  let rowY=56;
  function ownerOf(name){
    return [...places, ...subs.flatMap(s=>s.items)].find(it=>it.part && name.startsWith((it.part.id||'')+'.'));
  }
  function outward(pin){
    const owner=ownerOf(pin.name);
    if(!owner) return {x:pin.x, y:pin.y, side:true};
    const side=Math.abs(pin.x-owner.x)>=Math.abs(pin.y-owner.y);
    if(side) return {x:clip(pin.x+(pin.x<owner.x?-16:16), 12, W-12), y:pin.y, side:true};
    return {x:pin.x, y:clip(pin.y+(pin.y<owner.y?-16:16), 12, 1900), side:false};
  }
  function joinPins(a, b){
    let x1=a.x, y1=a.y, x2=b.x, y2=b.y;
    let side=true;
    if(a.pin){
      const step=outward(a);
      if(step.x!==a.x || step.y!==a.y) line(a.x, a.y, step.x, step.y);
      x1=step.x; y1=step.y; side=step.side;
    }
    if(b.pin){
      const step=outward(b);
      if(step.x!==b.x || step.y!==b.y) line(b.x, b.y, step.x, step.y);
      x2=step.x; y2=step.y;
      if(!a.pin) side=step.side;
    }
    if(x1===x2 || y1===y2) line(x1, y1, x2, y2);
    else if(side){ line(x1, y1, x1, y2); line(x1, y2, x2, y2); }
    else { line(x1, y1, x2, y1); line(x2, y1, x2, y2); }
  }

  function layoutPath(path, index){
    const nodes=path.nodes;
    const pts=nodes.map(name=>{
      if(isTerm(name)) return {name, term:true};
      if(name.includes('.')){
        const n0=known(name);
        if(!n0) fail('Unknown pin '+name+'. Place the device first');
        return {name, x:n0.x, y:n0.y, pin:true};
      }
      const n0=known(name);
      return n0?{name,x:n0.x,y:n0.y}:{name};
    });

    const knownPts=pts.filter(p=>p.x!=null);
    if(!knownPts.length){
      const y=rowY;
      const count=pts.length;
      pts.forEach((p,i)=>{
        p.x=count===1?200:Math.round(64+272*i/Math.max(1,count-1));
        p.y=y;
        if(p.term) terminals.push({name:p.name,x:p.x,y:p.y+(GROUND.test(p.name)||/^(VEE|VSS)$/i.test(p.name)?0:0)});
        else setNet(p.name,p.x,p.y);
      });
      // If the path ends in a terminal, drop that end vertically.
      if(pts.at(-1).term && pts.length>=2){
        const prev=pts.at(-2);
        const end=pts.at(-1);
        const down=GROUND.test(end.name)||/^(VEE|VSS)$/i.test(end.name);
        end.x=prev.x; end.y=prev.y+(down?88:-48);
        terminals.at(-1).x=end.x; terminals.at(-1).y=end.y;
      }
      rowY+=120;
    }else{
      // Anchor on the first known point and grow away from it.
      let anchor=pts.findIndex(p=>p.x!=null);
      for(let i=anchor+1;i<pts.length;i++){
        if(pts[i].x!=null) continue;
        const prev=pts[i-1];
        const pin=prev.pin?known(prev.name):null;
        let dx=64, dy=0;
        if(prev.pin){
          const px=prev.x, py=prev.y;
          const owner=[...places, ...subs.flatMap(s=>s.items)].find(it=>it.part && prev.name.startsWith((it.part.id||'')+'.'));
          if(owner){
            if(Math.abs(px-owner.x)>=Math.abs(py-owner.y)){
              dx=px<owner.x?-64:64; dy=0;
            }else{
              dx=0; dy=py<owner.y?-52:52;
            }
          }
          if(prev.y+dy<32) dy=32-prev.y;
          if(prev.x+dx<24) dx=24-prev.x;
          if(prev.x+dx>376) dx=376-prev.x;
        }else if(pts[i].term){
          dx=0; dy=(GROUND.test(pts[i].name)||/^(VEE|VSS)$/i.test(pts[i].name))?88:-48;
        }
        pts[i].x=prev.x+dx; pts[i].y=prev.y+dy;
        if(pts[i].term) terminals.push({name:pts[i].name,x:pts[i].x,y:pts[i].y});
        else setNet(pts[i].name, pts[i].x, pts[i].y);
      }
      for(let i=anchor-1;i>=0;i--){
        if(pts[i].x!=null) continue;
        const next=pts[i+1];
        let dx=-64, dy=0;
        if(next.pin){
          const owner=[...places, ...subs.flatMap(s=>s.items)].find(it=>it.part && next.name.startsWith((it.part.id||'')+'.'));
          if(owner){
            if(Math.abs(next.x-owner.x)>=Math.abs(next.y-owner.y)){
              dx=next.x<owner.x?-64:64; dy=0;
            }else{
              dx=0; dy=next.y<owner.y?-52:52;
            }
          }
        }
        pts[i].x=next.x+dx; pts[i].y=next.y+dy;
        if(pts[i].x<24) pts[i].x=24;
        if(pts[i].x>376) pts[i].x=376;
        if(pts[i].y<28) pts[i].y=28;
        if(pts[i].term) terminals.push({name:pts[i].name,x:pts[i].x,y:pts[i].y});
        else setNet(pts[i].name, pts[i].x, pts[i].y);
      }
      // Remaining terminals that were known? terminals only pushed when assigned.
      pts.forEach(p=>{
        if(p.term && p.x!=null && !terminals.some(t=>t.x===p.x && t.y===p.y && t.name===p.name))
          terminals.push({name:p.name,x:p.x,y:p.y});
      });
    }

    for(let i=0;i<path.parts.length;i++){
      const a=pts[i], b=pts[i+1];
      if(a.x==null||b.x==null) fail('Unplaced node '+(a.x==null?a.name:b.name));
      if(!path.parts[i] && (a.pin || b.pin)){
        joinPins(a, b);
      }else if(a.x!==b.x && a.y!==b.y){
        // Orthogonal elbow, then the part on the second leg.
        const mx=b.x, my=a.y;
        wire(a.x,a.y,mx,my);
        bipole(path.parts[i], mx, my, b.x, b.y);
      }else bipole(path.parts[i], a.x, a.y, b.x, b.y);
      if(!a.term && !a.pin && !a.name.includes('.')) fill(a.x-2,a.y-2,a.x+2,a.y+2);
    }
    const last=pts.at(-1);
    if(last && !last.term && !last.pin && !String(last.name).includes('.'))
      fill(last.x-2,last.y-2,last.x+2,last.y+2);
    pts.forEach(p=>{
      if(!p.term && !p.pin && !String(p.name).includes('.'))
        nodeLabels.push({name:p.name, x:p.x, y:p.y});
    });
  }

  function paintNodeLabels(){
    const used=[];
    const seen=[];
    for(const p of nodeLabels){
      if(seen.some(s=>s.name===p.name && Math.abs(s.x-p.x)<28 && Math.abs(s.y-p.y)<28)) continue;
      seen.push(p);
      const spots=[
        [p.x, Math.max(10, p.y-16)],
        [p.x-30, p.y],
        [p.x+30, p.y],
        [p.x, p.y+16]
      ];
      let lx=spots[0][0], ly=spots[0][1];
      for(const [cx,cy] of spots){
        const crowded=used.some(u=>Math.abs(u.x-cx)<42 && Math.abs(u.y-cy)<28);
        const onWire=upright.some(v=>Math.abs(v.x-cx)<16 && cy>v.y1-8 && cy<v.y2+8)
          || flat.some(h=>Math.abs(h.y-cy)<10 && cx>h.x1-18 && cx<h.x2+18);
        if(!crowded && !onWire){
          lx=cx; ly=cy; break;
        }
      }
      if(lx<16) lx=16;
      if(lx>384) lx=384;
      text(lx, ly, 40, p.name);
      used.push({x:lx, y:ly});
    }
    nodeLabels.length=0;
  }

  placeDevices(places);
  paths.forEach((path,i)=>layoutPath(path,i));
  paintNodeLabels();
  for(const group of subs){
    const start=d.length;
    const savedNets=new Map(nets);
    nets.clear();
    placeDevices(group.items);
    group.items.filter(it=>it.nodes).forEach((path,i)=>layoutPath(path,i));
    paintNodeLabels();
    const xs=[], ys=[];
    for(let i=start;i<d.length;i++){
      const it=d[i];
      if(it[0]==='text'){ xs.push(it[1]-it[3]/2, it[1]+it[3]/2); ys.push(it[2]-6, it[2]+6); }
      else if(it[0]==='fill' || it[0]==='box'){ xs.push(it[1], it[3]); ys.push(it[2], it[4]); }
      else { xs.push(it[1], it[3]); ys.push(it[2], it[4]); }
    }
    if(xs.length){
      const x1=Math.max(4, Math.min(...xs)-12), y1=Math.max(4, Math.min(...ys)-16);
      const x2=Math.min(W-4, Math.max(...xs)+12), y2=Math.min(1980, Math.max(...ys)+12);
      d.splice(start, 0, ['box', X(x1), Y(y1), X(x2), Y(y2)]);
      text((x1+x2)/2, y1+10, 60, group.name);
    }
    for(const [name, net] of savedNets) if(!nets.has(name)) nets.set(name, net);
  }
  for(const b of buses){
    const a=nets.get(b.from), c=nets.get(b.to);
    if(!a||!c) fail('Bus endpoints must be known nodes');
    line(a.x,a.y,c.x,c.y); line(a.x,a.y+3,c.x,c.y+3);
    const mx=Math.round((a.x+c.x)/2), my=Math.round((a.y+c.y)/2);
    line(mx-4,my-6,mx+4,my+6); text(mx, my-12, 48, b.name+'/'+b.width);
  }
  for(const c of crosses){
    line(c.x-14,c.y,c.x-5,c.y);
    line(c.x-5,c.y,c.x,c.y-8);
    line(c.x,c.y-8,c.x+5,c.y);
    line(c.x+5,c.y,c.x+14,c.y);
    line(c.x,c.y-14,c.x,c.y+14);
  }
  for(const t of terminals){
    if(GROUND.test(t.name)) groundAt(t.x, t.y, t.name.toLowerCase());
    else supplyAt(t.x, t.y, t.name);
  }
  if(!d.length) fail('Circuit produced no drawing');
  let H=64;
  for(const it of d){
    H=Math.max(H, it[2]+18);
    if(it[0]!=='text') H=Math.max(H, it[4]+18);
  }
  H=clip(H,64,2000);
  for(const it of d){
    if(it[2]>H) it[2]=H;
    if(it[0]!=='text' && it[4]>H) it[4]=H;
  }
  return [n.heading(heading(locale,reference,title)), n.drawing(W,H,d)];
}

export default {
  circuit:{
    label:'Circuit',counter:'circuit',document:true,
    parse(input,n){
      let {title,body,form}=input;
      const raw=form==='line'?title:body;
      if(looksExtended(raw||'')) return extendedParse(input,n);
      try{ return legacyParse(input,n); }
      catch(err){
        if(/Expected R1 10k/.test(err.message)){
          try{ return extendedParse(input,n); }
          catch(next){ throw /Unknown component|Unknown pin|Place |subcircuit|Bus |canvas|Label /.test(next.message)?next:err; }
        }
        throw err;
      }
    }
  }
};
