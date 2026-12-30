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
  if(/\b(pot|varistor|thermistor|photoresistor|zener|schottky|led|battery|ammeter|voltmeter|npn|pnp|nmos|opamp|and|or|nand|nor|xor|mux|chip|sevenseg|transformer|antenna|relay|motor|fuse|lamp)\b/i.test(body))
    return true;
  if(/\b(VCC|VEE|VDD|VSS|SGND)\b/.test(body)) return true;
  if(/\bS\d*\s+(push|spdt|toggle)\b/.test(body)) return true;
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
      const part=parsePart(pl[1]+(extra && !/^[vil]=/.test(extra) && !/^(reverse|mirror)\b/.test(pl[1]) ? '' : ''));
      const more=parseAnns(extra);
      if(more.ann.label) part.label=cleanLabel(more.ann.label);
      if(more.ann.volt) part.volt=more.ann.volt;
      if(more.ann.curr) part.curr=more.ann.curr;
      if(more.rest) part.value=more.rest;
      if(/\breverse\b/.test(extra)) part.reverse=true;
      if(/\bmirror\b/.test(extra)) part.mirror=true;
      const item={part, x:+pl[2], y:+pl[3]};
      (sub?sub.items:places).push(item);
      continue;
    }
    const bu=/^bus\s+(\S+)\s+(\d{1,2})\s+from\s+(\S+)\s+to\s+(\S+)$/.exec(line);
    if(bu){ buses.push({name:cleanLabel(bu[1]), width:+bu[2], from:bu[3], to:bu[4]}); continue; }
    const cr=/^cross\s+(\d{1,4})(?:\s*,\s*|\s+)(\d{1,4})$/.exec(line);
    if(cr){ crosses.push({x:+cr[1], y:+cr[2]}); continue; }
    const raw=line.replace(/^wire\s+/,'');
    if(!raw.includes('--')) fail('Expected node -- part -- node, place, bus or cross');
    const segs=raw.split('--').map(s=>s.trim());
    if(segs.length<3 || segs.length%2!==1) fail('Expected IN -- R1 10k -- OUT');
    const nodes=[], parts=[];
    for(let i=0;i<segs.length;i++){
      if(i%2===0){
        if(!segs[i] || !/^[\w.]+$/.test(segs[i])) fail('Invalid node '+segs[i]);
        nodes.push(segs[i]);
      }else parts.push(parsePart(segs[i]));
    }
    (sub?sub.items:paths).push({nodes, parts});
  }
  if(sub) fail('Missing end for subcircuit '+sub.name);

  const W=400, scale=size==='small'?0.8:size==='large'?1.2:1;
  const d=[];
  const push=(op)=>{ if(d.length>=512) fail('Drawing exceeds 512 items'); d.push(op); };
  const line=(x1,y1,x2,y2)=>push(['line',clip(x1,0,W),clip(y1,0,2000),clip(x2,0,W),clip(y2,0,2000)]);
  const text=(x,y,w,s)=>push(['text',clip(x,0,W),clip(y,0,2000),Math.max(1,clip(w,1,W)),cleanLabel(s)]);
  const fill=(x1,y1,x2,y2)=>push(['fill',clip(Math.min(x1,x2),0,W),clip(Math.min(y1,y2),0,2000),
                                        clip(Math.max(x1,x2),0,W),clip(Math.max(y1,y2),0,2000)]);
  const box=(x1,y1,x2,y2)=>push(['box',clip(Math.min(x1,x2),0,W),clip(Math.min(y1,y2),0,2000),
                                       clip(Math.max(x1,x2),0,W),clip(Math.max(y1,y2),0,2000)]);

  const nets=new Map();
  function net(name,x,y){
    if(!nets.has(name)) nets.set(name,{name,x,y,hits:0});
    const n0=nets.get(name); n0.hits++;
    if(x!=null){ n0.x=x; n0.y=y; }
    return n0;
  }

  // Place path nets. First series path is a rail; later paths attach as shunts or extra rows.
  let railY=52, row=0;
  function placePath(path, yHint){
    const count=path.nodes.length;
    const y=yHint ?? railY+row*70;
    path.nodes.forEach((name,i)=>{
      if(nets.has(name) && GROUND.test(name)===false && SUPPLY.test(name)===false) return;
      const x=count===1?200:Math.round(48+304*i/Math.max(1,count-1));
      net(name, nets.has(name)?nets.get(name).x:x, nets.has(name)?nets.get(name).y:y);
    });
    // If start exists and end is ground/supply, treat as shunt.
    const a=path.nodes[0], b=path.nodes.at(-1);
    if(path.nodes.length===2 && nets.has(a) && (GROUND.test(b)||SUPPLY.test(b))){
      const src=nets.get(a);
      const down=GROUND.test(b) || /^(VEE|VSS)$/i.test(b);
      net(b, src.x, src.y+(down?84:-40)*scale);
    }
    row++;
  }
  paths.forEach((p,i)=>placePath(p, i===0?52:null));
  for(const group of subs){
    for(const item of group.items){
      if(item.nodes) placePath(item, railY+row*70);
    }
  }

  const ring=[[14,0],[13,5],[10,10],[5,13],[0,14],[-5,13],[-10,10],[-13,5],
              [-14,0],[-13,-5],[-10,-10],[-5,-13],[0,-14],[5,-13],[10,-10],[13,-5]];

  function bipole(part, a, b, c, e){
    const vertical=Math.abs(a-c)<2, mid=Math.round(vertical?(b+e)/2:(a+c)/2);
    const dir=(part.reverse||part.mirror)?-1:1;
    const point=(p,q)=>vertical?[a+q, mid+p]:[mid+p, b+q];
    const stroke=(p,q,r,s)=>line(...point(p,q),...point(r,s));
    const half=Math.round(16*scale);
    line(a,b,...point(-half,0)); line(...point(half,0),c,e);
    const k=part.kind;
    if(k==='C'||k==='cvar'||k==='cpol'){
      for(const p of [-3,3]) stroke(p,-10,p,10);
      if(k==='cpol') stroke(-7,-6,-7,6);
      if(k==='cvar') stroke(-10,8,10,-8);
    }else if(k==='L'||k==='lvar'){
      for(let i=-18;i<18;i+=9){ stroke(i,0,i+2,-6); stroke(i+2,-6,i+7,-6); stroke(i+7,-6,i+9,0); }
      if(k==='lvar') stroke(-10,8,10,-8);
    }else if(k==='R'||k==='pot'||k==='varistor'||k==='thermistor'||k==='photoR'||k==='rheostat'){
      if(style==='american' && k==='R'){
        stroke(-16,0,-12,-6); stroke(-12,-6,-6,6); stroke(-6,6,0,-6); stroke(0,-6,6,6); stroke(6,6,12,-6); stroke(12,-6,16,0);
      }else{
        for(const q of [-5,5]) stroke(-16,q,16,q);
        for(const p of [-16,16]) stroke(p,-5,p,5);
      }
      if(k==='pot'||k==='rheostat'){ stroke(0,-5,0,-14); stroke(-4,-14,4,-14); }
      if(k==='varistor') text(...point(0,-16), 28, 'U');
      if(k==='thermistor') stroke(-12,10,12,10);
      if(k==='photoR'){ stroke(-8,-12,-4,-16); stroke(8,-12,4,-16); }
    }else if(['D','zener','schottky','led','photoD','tunnel','varicap','tvs'].includes(k)){
      const cathode=dir*9;
      stroke(-cathode,-10,-cathode,10);
      for(const q of [-10,10]) stroke(-cathode,q,cathode,0);
      if(k==='zener'){ stroke(cathode,-10,cathode,10); stroke(cathode,-10,cathode+4*dir,-10); stroke(cathode,10,cathode-4*dir,10); }
      else if(k==='schottky'){ stroke(cathode,-10,cathode,10); stroke(cathode,-10,cathode-4*dir,-6); stroke(cathode,10,cathode+4*dir,6); }
      else stroke(cathode,-10,cathode,10);
      if(k==='led'||k==='photoD'){ stroke(4,-12,10,-18); stroke(8,-10,14,-16); }
      if(k==='tunnel') stroke(-cathode-3,-10,-cathode-3,10);
      if(k==='tvs') stroke(-dir*9,-10,dir*9,10);
    }else if(k==='S'||k==='switch'){
      stroke(-12,0,-5,0); stroke(5,0,12,0);
      const [x0,y0]=point(-5,0), [x1,y1]=point(5,0);
      fill(x0-2,y0-2,x0+2,y0+2); fill(x1-2,y1-2,x1+2,y1+2);
      const st=part.value||'open';
      if(st==='closed') stroke(-5,4,5,4);
      else if(st==='push'){ stroke(-5,0,5,0); stroke(0,-8,0,0); stroke(-4,-8,4,-8); }
      else if(st==='spdt'){ stroke(-5,0,6,-8); stroke(8,6,12,6); }
      else stroke(-5,0,7,-8);
    }else if(['V','I','battery','sine','square','cvsource','cisource'].includes(k)){
      if(k==='battery'){
        stroke(-4,-10,-4,10); stroke(4,-6,4,6); stroke(-10,0,-4,0); stroke(4,0,10,0);
      }else{
        ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
        if(k==='I'||k==='cisource'){ stroke(-8*dir,0,6*dir,0); stroke(6*dir,0,1*dir,-4); stroke(6*dir,0,1*dir,4); }
        else if(k==='sine'){ stroke(-8,0,-4,-5); stroke(-4,-5,0,0); stroke(0,0,4,5); stroke(4,5,8,0); }
        else if(k==='square'){ stroke(-8,4,-8,-4); stroke(-8,-4,0,-4); stroke(0,-4,0,4); stroke(0,4,8,4); }
        else {
          for(const sign of [1,-1]){
            const [u,v]=point(-6*sign*dir,0);
            line(u-4,v,u+4,v);
            if(sign===1) line(u,v-4,u,v+4);
          }
        }
      }
      if(k==='cvsource'||k==='cisource'){ stroke(-10,-10,10,10); }
    }else if(['ammeter','voltmeter','ohmmeter','wattmeter'].includes(k)){
      ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
      text(...point(0,1), 16, k==='ammeter'?'A':k==='voltmeter'?'V':k==='ohmmeter'?'ohm':'W');
    }else if(k==='spring'){
      stroke(-16,0,-12,0); stroke(-12,0,-8,-7); stroke(-8,-7,-4,7); stroke(-4,7,0,-7); stroke(0,-7,4,7); stroke(4,7,8,-7); stroke(8,-7,12,0); stroke(12,0,16,0);
    }else if(k==='damper'){
      stroke(-16,0,-8,0); box(...point(-8,-7), ...point(6,7)); stroke(6,0,16,0); stroke(6,-7,6,7);
    }else if(k==='mass'){
      box(...point(-10,-8), ...point(10,8));
    }else if(k==='fuse'){
      for(const q of [-4,4]) stroke(-14,q,14,q);
      stroke(-14,-4,-14,4); stroke(14,-4,14,4); stroke(-8,0,8,0);
    }else if(k==='lamp'){
      ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
      stroke(-6,-6,6,6); stroke(-6,6,6,-6);
    }else if(k==='speaker'||k==='buzzer'){
      stroke(-10,-6,-10,6); stroke(-10,-6,-2,-10); stroke(-10,6,-2,10); stroke(-2,-10,-2,10); stroke(2,-4,8,-8); stroke(2,4,8,8);
    }else if(k==='mic'){
      ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
      stroke(0,14,0,18);
    }else if(k==='crystal'){
      stroke(-4,-10,-4,10); stroke(4,-10,4,10); box(...point(-10,-6),...point(10,6));
    }else if(k==='antenna'){
      stroke(0,10,0,-4); stroke(-10,-4,10,-4); stroke(-8,-4,0,-14); stroke(8,-4,0,-14);
    }else if(k==='motor'||k==='generator'){
      ring.forEach((p,i)=>stroke(...p,...ring[(i+1)%ring.length]));
      text(...point(0,1), 16, k==='motor'?'M':'G');
    }else if(k==='currarrow'||k==='voltarrow'){
      stroke(-10*dir,0,8*dir,0); stroke(8*dir,0,2*dir,-4); stroke(8*dir,0,2*dir,4);
    }else if(k==='terminal'||k==='ocirc'||k==='circ'){
      const r=k==='circ'?3:5;
      stroke(-r,0,r,0);
      if(k!=='terminal'){ ring.slice(0,8).forEach((p,i)=>stroke(p[0]*r/14,p[1]*r/14, ring[(i+1)%8][0]*r/14, ring[(i+1)%8][1]*r/14)); }
      else fill(...point(-2,-2), ...point(2,2));
    }else if(k==='connector'){
      stroke(-8,-6,8,-6); stroke(-8,6,8,6); stroke(-8,-6,-8,6); stroke(4,-6,8,0); stroke(4,6,8,0);
    }else if(k==='block'||k==='adc'||k==='dac'||k==='filter'||k==='mixer'||k==='oscillator'){
      box(...point(-14,-10),...point(14,10));
      text(...point(0,1), 26, k==='block'?(part.value||'H'):k);
    }else if(k==='jumper'){
      stroke(-12,0,12,0);
    }else if(k==='gnd'||k==='sgnd'||k==='pgnd'||k==='vcc'||k==='vee'){
      // drawn as a terminator below
    }else{
      for(const q of [-5,5]) stroke(-16,q,16,q);
      for(const p of [-16,16]) stroke(p,-5,p,5);
    }
    const lx=vertical?a-40:mid, ly=vertical?mid:b-(18);
    text(lx, ly, vertical?38:Math.max(24, Math.abs(c-a)-4), part.label);
    if(part.volt){
      text(vertical?a+28:mid, vertical?mid-16:b+18, 36, part.volt);
      stroke(vertical?8:-10, vertical?-10:-14, vertical?8:10, vertical?10:-14);
    }
    if(part.curr){
      text(vertical?a+28:mid, vertical?mid+16:b+28, 36, part.curr);
      stroke(-8, 12, 8, 12); stroke(8,12,3,9); stroke(8,12,3,15);
    }
  }

  function groundAt(x,y,kind='gnd'){
    if(kind==='sgnd'){ line(x,y,x,y+8); line(x-10,y+8,x+10,y+8); line(x-6,y+12,x+6,y+12); }
    else if(kind==='pgnd'){ line(x,y,x,y+8); box(x-8,y+8,x+8,y+16); }
    else { for(let k=0;k<3;k++) line(x-11+k*4,y+k*4,x+11-k*4,y+k*4); }
  }
  function supplyAt(x,y,name){
    const up=/^(VCC|VDD)$/i.test(name);
    line(x,y,x,y+(up?-12:12));
    if(up){ line(x-10,y-12,x+10,y-12); text(x,y-22,36,name); }
    else { line(x-10,y+12,x+10,y+12); line(x-6,y+16,x+6,y+16); text(x,y+26,36,name); }
  }

  function drawPath(path){
    for(let i=0;i<path.parts.length;i++){
      const a=net(path.nodes[i]), b=net(path.nodes[i+1]);
      if(a.x==null||b.x==null) fail('Unplaced node '+(a.x==null?a.name:b.name));
      bipole(path.parts[i], a.x, a.y, b.x, b.y);
    }
  }

  function pinsFor(kind){
    if(kind==='npn'||kind==='pnp') return {b:[-18,0], c:[10,-16], e:[10,16]};
    if(kind==='nmos'||kind==='pmos'||kind==='njfet'||kind==='pjfet') return {g:[-18,0], d:[10,-16], s:[10,16]};
    if(kind==='triode'||kind==='pentode') return {g:[-16,8], a:[0,-18], k:[0,18]};
    if(kind==='opamp'||kind==='amp') return {'+':[-18,-8], '-':[-18,8], out:[18,0]};
    if(kind==='not'||kind==='buffer') return {in:[-18,0], out:[18,0]};
    if(['and','or','nand','nor','xor','xnor'].includes(kind)) return {a:[-18,-8], b:[-18,8], y:[18,0]};
    if(kind==='dff'||kind==='tff'||kind==='latch') return {d:[-20,-8], clk:[-20,8], q:[20,0]};
    if(kind==='jkff'||kind==='srff') return {j:[-20,-10], k:[-20,10], q:[20,0]};
    if(kind==='mux'||kind==='demux') return {a:[-16,-10], b:[-16,10], s:[0,16], y:[16,0]};
    if(kind==='transformer') return {p1:[-18,-10], p2:[-18,10], s1:[18,-10], s2:[18,10]};
    if(kind==='relay') return {coil:[-18,0], a:[18,-8], b:[18,8]};
    if(kind==='chip') return {p1:[-20,-8], p2:[-20,8], p3:[20,-8], p4:[20,8]};
    if(kind==='sevenseg') return {in:[-16,0]};
    return {};
  }

  function device(part, x, y){
    const k=part.kind, m=part.mirror?-1:1, r=part.reverse?-1:1;
    const P=(dx,dy)=>[x+dx*m, y+dy*r];
    const S=(a,b,c,e)=>line(...P(a,b),...P(c,e));
    if(k==='npn'||k==='pnp'){
      S(-18,0,-6,0); S(-6,-14,-6,14); S(-6,-8,10,-16); S(-6,8,10,16);
      if(k==='npn'){ S(10,16,4,12); S(10,16,8,8); } else { S(-6,8,0,12); S(-6,8,-2,2); }
    }else if(['nmos','pmos','njfet','pjfet'].includes(k)){
      S(-18,0,-8,0); S(-8,-14,-8,14); S(-4,-14,-4,14); S(-4,-10,10,-16); S(-4,10,10,16); S(-4,0,10,0);
      if(k==='pmos'||k==='pjfet'){ S(-8,0,-12,-4); S(-8,0,-12,4); }
    }else if(k==='triode'||k==='pentode'){
      ring.forEach((p,i)=>line(x+p[0],y+p[1], x+ring[(i+1)%ring.length][0], y+ring[(i+1)%ring.length][1]));
      S(0,-14,0,-8); S(-8,6,8,6); S(0,14,0,8);
      if(k==='pentode'){ S(-8,-2,8,-2); S(-8,2,8,2); }
    }else if(k==='opamp'||k==='amp'){
      S(-16,-16,-16,16); S(-16,-16,16,0); S(-16,16,16,0);
      text(x-8,y-6,12,'+'); text(x-8,y+8,12,'-');
    }else if(['and','nand','or','nor','xor','xnor','not','buffer'].includes(k)){
      if(k==='and'||k==='nand'){ S(-14,-12,-14,12); S(-14,-12,4,-12); S(-14,12,4,12); S(4,-12,12,0); S(4,12,12,0); }
      else if(k==='not'||k==='buffer'){ S(-12,-10,-12,10); S(-12,-10,12,0); S(-12,10,12,0); }
      else { S(-14,-12,-8,0); S(-14,12,-8,0); S(-8,-12,6,-8); S(-8,12,6,8); S(6,-8,12,0); S(6,8,12,0); if(k==='xor'||k==='xnor') S(-18,-12,-12,0), S(-18,12,-12,0); }
      if(k==='nand'||k==='nor'||k==='xnor'||k==='not'){ fill(x+13*m,y-2,x+17*m,y+2); }
    }else if(['dff','jkff','srff','tff','latch'].includes(k)){
      box(x-16,y-18,x+16,y+18); text(x,y,28,k.toUpperCase());
    }else if(k==='mux'||k==='demux'){
      S(-12,-16,-12,16); S(-12,-16,12,-8); S(-12,16,12,8); S(12,-8,12,8);
      text(x,y,24,k);
    }else if(k==='transformer'){
      for(let i=-12;i<=6;i+=6){ S(-8,i,-8,i+3); S(-8,i+3,-2,i+3); }
      for(let i=-12;i<=6;i+=6){ S(8,i,8,i+3); S(8,i+3,2,i+3); }
      S(0,-14,0,14);
    }else if(k==='relay'){
      box(x-16,y-8,x-2,y+8); S(8,-10,16,-10); S(8,10,16,10); S(8,-10,14,6);
    }else if(k==='chip'){
      box(x-18,y-16,x+18,y+16); text(x,y,32, part.value||part.id||'IC');
      S(-18,-8,-24,-8); S(-18,8,-24,8); S(18,-8,24,-8); S(18,8,24,8);
    }else if(k==='sevenseg'){
      const digit=String(part.value||'8');
      const on={
        '0':'abcdef','1':'bc','2':'abged','3':'abgcd','4':'fgbc','5':'afgcd',
        '6':'afgedc','7':'abc','8':'abcdefg','9':'abcfgd'
      }[digit]||'abcdefg';
      const seg={
        a:[x-8,y-16,x+8,y-16], b:[x+8,y-16,x+8,y], c:[x+8,y,x+8,y+16],
        d:[x-8,y+16,x+8,y+16], e:[x-8,y,x-8,y+16], f:[x-8,y-16,x-8,y], g:[x-8,y,x+8,y]
      };
      for(const [name,pts] of Object.entries(seg)) if(on.includes(name)) line(...pts);
      box(x-12,y-20,x+12,y+20);
    }else if(MULTI.has(k)){
      box(x-16,y-12,x+16,y+12);
    }
    text(x, y+(k==='sevenseg'?32:28), 48, part.label);
    const pins=pinsFor(k);
    part.pins={};
    for(const [name,off] of Object.entries(pins)){
      const [px,py]=P(off[0],off[1]);
      part.pins[name]={x:px,y:py};
      net((part.id||part.label)+'.'+name, px, py);
    }
  }

  // Draw
  let maxY=80;
  for(const path of paths) drawPath(path);
  for(const item of places){
    if(item.x>W-8||item.y>1900) fail('Place coordinates outside the canvas');
    device(item.part, item.x, item.y);
    maxY=Math.max(maxY, item.y+40);
  }
  for(const group of subs){
    const start=d.length;
    for(const item of group.items){
      if(item.nodes) drawPath(item);
      else { device(item.part, item.x, item.y); maxY=Math.max(maxY, item.y+40); }
    }
    const xs=[], ys=[];
    for(let i=start;i<d.length;i++){
      const it=d[i];
      if(it[0]==='text'){
        xs.push(it[1]-it[3]/2, it[1]+it[3]/2);
        ys.push(it[2]-6, it[2]+6);
      }else{
        xs.push(it[1], it[3]); ys.push(it[2], it[4]);
      }
    }
    if(xs.length){
      const x1=Math.max(4, Math.min(...xs)-10), y1=Math.max(4, Math.min(...ys)-10);
      const x2=Math.min(W-4, Math.max(...xs)+10), y2=Math.min(1980, Math.max(...ys)+10);
      box(x1,y1,x2,y2); text((x1+x2)/2, y1+10, 60, group.name);
      maxY=Math.max(maxY, y2);
    }
  }
  for(const b of buses){
    const a=nets.get(b.from), c=nets.get(b.to);
    if(!a||!c) fail('Bus endpoints must be known nodes');
    line(a.x,a.y,c.x,c.y); line(a.x,a.y+3,c.x,c.y+3);
    const mx=Math.round((a.x+c.x)/2), my=Math.round((a.y+c.y)/2);
    line(mx-4,my-6,mx+4,my+6); text(mx, my-10, 40, b.name+'/'+b.width);
  }
  for(const c of crosses){
    line(c.x-8,c.y,c.x-3,c.y); line(c.x+3,c.y,c.x+8,c.y);
    line(c.x,c.y-8,c.x,c.y-3); line(c.x,c.y+3,c.x,c.y+8);
    maxY=Math.max(maxY,c.y+12);
  }
  for(const n0 of nets.values()){
    if(n0.x==null) continue;
    maxY=Math.max(maxY, n0.y+20);
    if(GROUND.test(n0.name)) groundAt(n0.x, n0.y, n0.name.toLowerCase());
    else if(SUPPLY.test(n0.name) || n0.name==='vcc') supplyAt(n0.x, n0.y, n0.name.toUpperCase());
    else if(!n0.name.includes('.')){
      fill(n0.x-2,n0.y-2,n0.x+2,n0.y+2);
      if(n0.y<=52) text(n0.x, 12, 56, n0.name);
    }
  }
  if(!d.length) fail('Circuit produced no drawing');
  const H=clip(Math.max(64, maxY+16), 64, 2000);
  // Re-clip any text y that exceeded H by growing handled above; ensure items fit.
  for(const it of d){
    if(it[2]>H || (it[4]??it[2])>H) fail('Drawing exceeds canvas height');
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
        if(/Expected R1 10k|Expected rail node|Invalid or duplicate rail|Expected IN --|Switch state is open or closed/.test(err.message)){
          try{ return extendedParse(input,n); }
          catch(next){ throw /Unknown component|Place |subcircuit|Bus |canvas|Label /.test(next.message)?next:err; }
        }
        throw err;
      }
    }
  }
};
