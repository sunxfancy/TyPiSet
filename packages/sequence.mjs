import {heading} from './i18n.mjs';

function bytes(s){
  let n=0;
  for(const ch of String(s)){
    const c=ch.codePointAt(0);
    n += c<0x80?1:c<0x800?2:c<0x10000?3:4;
  }
  return n;
}
function clean(s, what='label'){
  const t=String(s??'').trim();
  if(!t) throw Error('Expected a '+what);
  if(bytes(t)>128) throw Error(what+' exceeds 128 bytes');
  if(/[|$\x00-\x1f]|\[@/.test(t)) throw Error(what+' contains a reserved character');
  return t;
}
function clip(v,lo,hi){ return Math.max(lo, Math.min(hi, Math.round(v))); }

function diagram(label, draw, limit=14) {
  return { label, counter:label.toLowerCase(), document:true,
    parse({title,body,reference,locale,form},n) {
      if(form==='line'){
        if(label==='Timing'){
          body = /:/.test(title) ? title : ('W: '+title);
          title='';
        }else if(!body.trim()){
          body=title; title='';
        }
      }
      const rows=body.trim().split(/\n+/).map(s=>s.trim()).filter(s=>s);
      if(!body.trim() || rows.length>limit)throw Error('Expected 1-'+limit+' lines');
      const ink=[];
      const height=draw(rows,ink);
      return [n.heading(heading(locale,reference,title)),n.drawing(400,height,ink)];
    }
  };
}

function drawSequence(rows,d){
  const names=[], kinds=[], bias=[], stack=[], bars=[], messages=[], frames=[];
  let spacing=0, style='boxed', y=61, steps=0, extra=0;
  const declared=new Set();
  function actor(name){
    name=name.trim();
    if(!name)throw Error('Expected a participant name');
    if(!names.includes(name)){
      names.push(name);
      kinds.push(declared.has(name)?kindsDecl.get(name):'instance');
      bias.push(0);
    }
    return names.indexOf(name);
  }
  const kindsDecl=new Map();
  const open=[];
  const active=id=>stack.filter(frame=>frame.b===id).length;

  // First pass declarations may appear before messages.
  let i=0;
  for(; i<rows.length; i++){
    const row=rows[i];
    const inst=/^(instance|thread)\s+(\S+)$/.exec(row);
    if(inst){
      if(messages.length||open.length) throw Error('Declare participants before messages');
      const name=inst[2];
      if(declared.has(name)) throw Error('Duplicate participant '+name);
      declared.add(name);
      kindsDecl.set(name, inst[1]);
      actor(name);
      continue;
    }
    const sp=/^spacing\s+(\d{2,3})$/.exec(row);
    if(sp){ spacing=Number(sp[1]); if(spacing<40||spacing>120) throw Error('Spacing is 40-120'); continue; }
    const st=/^style\s+(boxed|plain|open)$/.exec(row);
    if(st){ style=st[1]; continue; }
    const bi=/^bias\s+(\S+)\s+(-?\d{1,2})$/.exec(row);
    if(bi){
      const id=actor(bi[1]);
      bias[id]=Number(bi[2]);
      if(Math.abs(bias[id])>24) throw Error('Lifeline bias is -24 to 24');
      continue;
    }
    break;
  }

  for(; i<rows.length; i++){
    const row=rows[i];
    const start=/^(opt|alt|loop)\s+(.{1,40})$/.exec(row);
    const other=/^else(?:\s+(.{1,40}))?$/.exec(row);
    if(start){
      open.push({kind:start[1],label:start[2],top:y-8,split:0,depth:open.length});
      y+=16;
      continue;
    }
    if(other){
      const cur=open.at(-1);
      if(!cur || cur.kind!=='alt' || cur.split)throw Error('else belongs inside one alt fragment');
      cur.split=y-6;
      cur.other=other[1]||'else';
      y+=16;
      continue;
    }
    if(row==='end'){
      const cur=open.pop();
      if(!cur)throw Error('end without an open fragment');
      if(cur.kind==='alt' && !cur.split)throw Error('alt needs an else branch');
      cur.bottom=y-18;
      frames.push(cur);
      y+=18;
      continue;
    }
    const tm=/^time\s+(.{1,24})$/.exec(row);
    if(tm){
      d._times??=[];
      d._times.push({text:clean(tm[1],'time'), y});
      y+=16;
      continue;
    }
    const lv=/^level\s+([+-]?\d)$/.exec(row);
    if(lv){
      const n=Number(lv[1]);
      if(n<-2||n>4) throw Error('Level adjustment is -2 to 4');
      y=Math.max(40, y+n*12);
      extra+=n;
      continue;
    }
    const result=/^return\s*:\s*(.+)$/.exec(row);
    if(result){
      const frame=stack.pop();
      if(!frame)throw Error('Return without an active call');
      frame.bottom=y;
      messages.push({a:frame.b,b:frame.a,from:frame.to,to:frame.from,
                     reply:true,delay:false,text:result[1],y});
    }else{
      const m=/^(.+?)\s*(--?>|=>|~>)\s*([^:]+?)\s*:\s*(.+)$/.exec(row);
      if(!m)throw Error('Expected a message, call or return');
      const a=actor(m[1].trim()), b=actor(m[3].trim());
      const call=m[2]==='=>';
      if(call && stack.length && stack[stack.length-1].b!==a)
        throw Error('Nested call must start at the active participant');
      const msg={a,b,from:active(a),to:active(b)+Number(call),reply:m[2]==='-->',
                 delay:m[2]==='~>',text:m[4],y};
      if(call){
        stack.push(msg);
        bars.push(msg);
      }
      messages.push(msg);
    }
    if(++steps>24)throw Error('Use at most 24 messages');
    const last=messages[messages.length-1];
    y+=last.a===last.b ? 52 : last.delay ? 46 : 34;
  }
  if(open.length)throw Error('Missing end for '+open.at(-1).kind);
  if(stack.length)throw Error('Missing return for call to '+names[stack[stack.length-1].b]);
  if(names.length>6)throw Error('At most six participants');
  if(names.length>5 && !spacing) spacing=64;
  const x=i=>{
    const base=names.length===1?200:
      spacing? Math.round(36+i*spacing) :
      Math.round(42+i*316/(names.length-1));
    const half=names.length>=5?35:40;
    let v=base+(bias[i]||0);
    if(v-half<2) v=half+2;
    if(v+half>398) v=398-half;
    return Math.round(v);
  };
  const inward=id=>x(id)>200?-1:1;
  const center=(id,depth)=>x(id)+inward(id)*Math.max(0,depth-1)*5;
  const edge=(id,depth,dir)=>center(id,depth)+(depth?5*dir:0);
  const w=names.length>=5?35:40, height=Math.min(2000, y-21);
  for(const frame of frames){
    frame.top=Math.max(34, frame.top);
    frame.bottom=Math.min(height-2, Math.max(frame.top+16, frame.bottom));
    if(frame.split)frame.split=Math.min(frame.bottom-12, Math.max(frame.top+14, frame.split));
  }
  names.forEach((name,i)=>{
    const kind=kinds[i]||'instance';
    d.push(['grid',x(i),31,x(i),height-2]);
    if(style==='plain' || kind==='thread' && style==='open'){
      d.push(['text',x(i),17,2*w-6,name]);
      if(kind==='instance') d.push(['line',x(i)-w+4,24,x(i)+w-4,24]);
    }else if(kind==='thread'){
      d.push(['box',x(i)-w,3,x(i)+w,31],['line',x(i)-w,31,x(i)+w,31],
             ['text',x(i),17,2*w-6,name]);
    }else{
      d.push(['box',x(i)-w,3,x(i)+w,31],['text',x(i),17,2*w-6,name]);
      if(declared.size && kind==='instance')
        d.push(['line',x(i)-w+6,26,x(i)+w-6,26]);
    }
  });
  for(const frame of frames){
    const inset=8+frame.depth*6;
    d.push(['box',inset,frame.top,400-inset,frame.bottom],
           ['text',48,frame.top+12,72,frame.kind+' '+frame.label]);
    if(frame.split){
      d.push(['line',inset,frame.split,400-inset,frame.split],
             ['text',48,frame.split+12,72,frame.other]);
    }
  }
  for(const bar of bars){
    const cx=center(bar.b,bar.to);
    d.push(['box',cx-5,bar.y+(bar.a===bar.b?18:0),cx+5,bar.bottom]);
  }
  for(const {a,b,from,to,reply,delay,text,y} of messages){
    function stroke(x0,y0,x1,y1){
      if(!reply){d.push(['line',x0,y0,x1,y1]);return;}
      const dx=Math.sign(x1-x0), dy=Math.sign(y1-y0);
      const length=Math.abs(x1-x0)+Math.abs(y1-y0);
      for(let p=0;p<length;p+=13){
        const q=Math.min(p+7,length);
        d.push(['line',x0+p*dx,y0+p*dy,x0+q*dx,y0+q*dy]);
      }
    }
    const self=a===b, dir=self?inward(a):Math.sign(b-a);
    const start=edge(a,from,dir), end=edge(b,to,self?dir:-dir);
    const tip=self?y+18:delay?y+16:y, arrow=self?-dir:dir;
    if(self){
      const bend=x(a)+60*dir;
      stroke(start,y,bend,y);
      stroke(bend,y,bend,tip);
      stroke(bend,tip,end,tip);
      d.push(['text',x(a)+40*dir,y-11,66,text]);
    }else if(delay){
      stroke(start,y,end,tip);
      d.push(['text',Math.round((start+end)/2),y-4,Math.abs(end-start)-8,text]);
    }else{
      stroke(start,y,end,y);
      d.push(['text',Math.round((start+end)/2),y-11,Math.abs(end-start)-8,text]);
    }
    d.push(['line',end-7*arrow,tip-4,end,tip],['line',end-7*arrow,tip+4,end,tip]);
  }
  for(const t of d._times||[]){
    d.push(['text',28,t.y,40,t.text],['line',40,t.y,52,t.y]);
  }
  delete d._times;
  if(d.length>512) throw Error('Drawing exceeds 512 items');
  return height;
}

function drawTiming(rows,d){
  const macros=new Map();
  const marks=[], overlays=[];
  let arrows=false, uncertain=false, grid=true;
  const signals=[];
  const names=new Set();

  function kindOf(ch){
    const map={
      '0':'L','1':'H', H:'H', L:'L', h:'h', l:'l',
      X:'X', x:'X', Z:'Z', z:'Z', C:'C', c:'C',
      U:'U', T:'T', D:'D', M:'M', G:'G', S:'S',
      u:'u', t:'t', m:'m', g:'g', s:'s',
      E:'E', e:'E'
    };
    if(ch==='hx') return 'hx';
    return map[ch];
  }

  function parseWave(text){
    const out=[];
    let i=0;
    const src=text.trim();
    function peek(){ return src[i]; }
    function eat(){ return src[i++]; }
    while(i<src.length){
      while(src[i]===' '||src[i]==='\t') i++;
      if(i>=src.length) break;
      let rep=1;
      // 0 and 1 stay levels so classic traces such as 01ZZ keep every slot.
      // A count is a single digit 2-9, or any count immediately before '{'.
      if(/[2-9]/.test(peek()) && /[{A-Za-z=]/.test(src[i+1]||'')){
        rep=Number(eat());
      }else if(/[1-9]/.test(peek())){
        let j=i;
        while(/[0-9]/.test(src[j]||'')) j++;
        if(src[j]==='{'){
          const num=src.slice(i,j);
          i=j;
          rep=Number(num);
          if(!rep||rep>16) throw Error('Repeat count is 1-16');
        }
      }
      let chunk=[];
      if(peek()==='{'){
        eat();
        const start=i;
        let depth=1;
        while(i<src.length && depth){
          if(src[i]==='{') depth++;
          else if(src[i]==='}') depth--;
          if(depth) i++;
        }
        if(depth) throw Error('Unclosed timing group');
        const inner=src.slice(start,i);
        eat();
        chunk=parseWave(inner);
      }else if(peek()==='='){
        eat();
        let lab='';
        while(i<src.length && src[i]!=='=') lab+=eat();
        if(src[i]!=='=') throw Error('Expected =label=');
        eat();
        if(!/^[A-Za-z0-9+._-]{1,8}$/.test(lab)) throw Error('Data label is 1-8 characters');
        chunk=[{kind:'D', label:lab, half:false}];
      }else if(src.startsWith('hx',i)||src.startsWith('hz',i)||src.startsWith('hc',i)){
        const tok=src.slice(i,i+2); i+=2;
        chunk=[{kind:tok==='hx'?'X':tok==='hz'?'Z':'C', half:true}];
      }else if(/[A-Za-z01?]/.test(peek()||'')){
        if(peek()==='?'){ eat(); chunk=[{kind:'E', half:false}]; }
        else {
          const ch=eat();
          // keep legacy: lowercase x,z,c stay full width
          if(ch==='x'||ch==='z'||ch==='c') chunk=[{kind:ch.toUpperCase(), half:false}];
          else if(ch==='h'||ch==='l') chunk=[{kind:ch==='h'?'H':'L', half:true}];
          else if('utmsgs'.includes(ch)) chunk=[{kind:ch.toUpperCase(), half:true}];
          else if(macros.has(ch) || macros.has(ch.toUpperCase())){
            chunk=parseWave(macros.get(ch)||macros.get(ch.toUpperCase()));
          }else{
            const k=kindOf(ch);
            if(!k) throw Error('Expected signal: 01XZ, C, UTMGS or =data=');
            chunk=[{kind:k==='h'?'H':k==='l'?'L':k, half:'hlutmsgs'.includes(ch)}];
          }
        }
      }else throw Error('Expected signal: 01XZ, C, UTMGS or =data=');
      for(let r=0;r<rep;r++) for(const bit of chunk) out.push({...bit});
    }
    if(!out.length) throw Error('Expected signal: 01XZ, C or =data=');
    return out;
  }

  function units(bits){
    return bits.reduce((n,b)=>n+(b.half?0.5:1),0);
  }

  for(const row of rows){
    const meta=/^meta\s+([A-Za-z])\s+(.+)$/.exec(row);
    if(meta){ macros.set(meta[1], meta[2]); continue; }
    if(row==='arrows' || row==='clock arrows'){ arrows=true; continue; }
    if(row==='uncertain' || row==='either'){ uncertain=true; continue; }
    if(row==='nogrid'){ grid=false; continue; }
    const mk=/^mark\s+(\S+)\s+(\d{1,2})\s+(.{1,24})$/.exec(row);
    if(mk){ marks.push({name:mk[1], slot:+mk[2], text:clean(mk[3],'mark')}); continue; }
    const ov=/^overlay\s+([^:]+):\s*(.+)$/.exec(row);
    if(ov){ overlays.push({name:ov[1].trim(), bits:parseWave(ov[2])}); continue; }
    const m=/^([^:]+):\s*(.+)$/.exec(row);
    if(!m) throw Error('Expected signal: 01XZ, C or =data=');
    const name=m[1].trim();
    if(names.has(name)) throw Error('Duplicate signal');
    names.add(name);
    signals.push({name, bits:parseWave(m[2]), text:m[2]});
  }
  if(!signals.length) throw Error('Expected signal: 01XZ, C or =data=');
  if(signals.length>14) throw Error('Use 1-14 unique signal names');

  const legacy=signals.every(s=>/^[\s01xXzZcC=A-Za-z0-9+._-]+$/.test(s.text) &&
    !/[UTMGSutmdDgGhHl?]/.test(s.text.replace(/=[^=]+=/g,'')) &&
    !/\d[{A-Za-z=]/.test(s.text) && !s.text.includes('{') && !macros.size);
  // The legacy detector is conservative: only classic 01XZC and =data=.
  const classic=signals.every(s=>{
    const token=/\s*(=([A-Za-z0-9+._-]{1,8})=|[01xXzZcC])/y;
    let at=0, n=0;
    const t=s.text;
    while(at<t.length){
      token.lastIndex=at;
      const m=token.exec(t);
      if(!m) return false;
      n++; at=token.lastIndex;
    }
    s._legacyCount=n;
    return n>0;
  }) && !macros.size && !marks.length && !overlays.length && !arrows && !uncertain && grid;

  let length=0;
  signals.forEach((sig,i)=>{
    const bits=sig.bits;
    const wide=bits.some(bit=>bit.kind==='C'||bit.kind==='D'||bit.kind==='U');
    const span=classic?bits.length:units(bits);
    const max=classic?(wide?8:16):16;
    if(!bits.length||span>max||length&&span!==length)
      throw Error(classic?(wide?'Clock and data traces use 1-8 time slots':
                       'Signals require the same 1-16 time slots'):
                       'Signals require the same 1-16 time units');
    length=span;
    const y=28+i*33, x=j=>Math.round(74+j*320/length);
    if(!i && grid) for(let j=0;j<=Math.ceil(length);j++){
      d.push(['grid',x(j),19,x(j), (signals.length)*33+19]);
      if(j<length)d.push(['text',Math.round((x(j)+x(Math.min(j+1,length)))/2),9,18,String(j)]);
    }
    d.push(['text',34,y+8,65,sig.name]);
    const high=y, low=y+17, floating=y+9;
    const level=bit=>bit==='H'||bit==='1'?high:bit==='L'||bit==='0'?low:floating;
    let cursor=0;
    for(let j=0;j<bits.length;j++){
      const bit=bits[j], prev=bits[j-1];
      const left=x(cursor), right=x(cursor+(bit.half?0.5:1));
      cursor += bit.half?0.5:1;
      if(bit.kind==='C'){
        const q=Math.round(left+(right-left)/4), r=Math.round(left+3*(right-left)/4);
        d.push(['line',left,low,q,low],['line',q,low,q,high],
               ['line',q,high,r,high],['line',r,high,r,low],['line',r,low,right,low]);
        if(arrows){
          d.push(['line',q,high-4,q,high],['line',q-3,high-3,q,high-6],['line',q+3,high-3,q,high-6]);
        }
        continue;
      }
      if(bit.kind==='S' || bit.kind==='s'){
        continue;
      }
      if(bit.kind==='D'||bit.kind==='U'){
        d.push(['line',left,high,right,high],['line',left,low,right,low]);
        const lab=bit.kind==='U'?'?':(bit.label||'D');
        d.push(['text',Math.round((left+right)/2),y+10,Math.max(12,right-left-4),lab]);
        // crossing transitions at cell edges
        d.push(['line',left,high,left+Math.min(6,right-left),low],
               ['line',left,low,left+Math.min(6,right-left),high]);
        continue;
      }
      if(bit.kind==='T'){
        const mid=Math.round((left+right)/2);
        const from=prev?level(prev.kind):low;
        const to=from===high?low:high;
        d.push(['line',left,from,mid,from],['line',mid,from,mid,to],['line',mid,to,right,to]);
        continue;
      }
      if(bit.kind==='M'){
        d.push(['line',left,floating,right,floating],
               ['line',left,high,right,low],['line',left,low,right,high]);
        continue;
      }
      if(bit.kind==='G'){
        const mid=Math.round((left+right)/2);
        const base=prev?level(prev.kind):low;
        const spike=base===high?low:high;
        d.push(['line',left,base,mid-2,base],['line',mid-2,base,mid,spike],
               ['line',mid,spike,mid+2,base],['line',mid+2,base,right,base]);
        continue;
      }
      if(bit.kind==='E' || (uncertain && prev && bit.kind!==prev.kind && (bit.kind==='H'||bit.kind==='L'))){
        d.push(['line',left,high,right,low],['line',left,low,right,high]);
        d.push(['line',left,floating,right,floating]);
        continue;
      }
      if(j && prev && prev.kind!=='C' && prev.kind!=='D' && prev.kind!=='U' &&
         bit.kind!==prev.kind && bit.kind!=='X' && prev.kind!=='X' &&
         bit.kind!=='S' && prev.kind!=='S'){
        d.push(['line',left,level(prev.kind),left,level(bit.kind)]);
      }
      if(bit.kind==='X'){
        d.push(['line',left,high,right,low],['line',left,low,right,high]);
      }else{
        d.push(['line',left,level(bit.kind),right,level(bit.kind)]);
      }
    }
  });

  for(const mk of marks){
    const idx=signals.findIndex(s=>s.name===mk.name);
    if(idx<0) throw Error('Mark names an unknown signal');
    if(mk.slot<0 || mk.slot>=length) throw Error('Mark slot is out of range');
    const y=28+idx*33, x=Math.round(74+(mk.slot+0.5)*320/length);
    d.push(['text',x,y-8,40,mk.text]);
  }
  for(const ov of overlays){
    const idx=signals.findIndex(s=>s.name===ov.name);
    if(idx<0) throw Error('Overlay names an unknown signal');
    const y=28+idx*33;
    d.push(['box',74,y-2,394,y+19]);
  }
  if(d.length>512) throw Error('Drawing exceeds 512 items');
  return signals.length*33+22;
}

export default {
  sequence:diagram('Sequence', drawSequence, 48),
  timing:diagram('Timing', drawTiming, 32)
};
