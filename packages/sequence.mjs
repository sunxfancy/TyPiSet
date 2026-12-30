import {heading} from './i18n.mjs';

function diagram(label, draw) {
  return { label, counter:label.toLowerCase(), document:true,
    parse({title,body,reference,locale},n) {
      const rows=body.trim().split(/\n+/).map(s=>s.trim());
      if(!body.trim() || rows.length>14)throw Error('Expected 1-14 lines');
      const ink=[];
      const height=draw(rows,ink);
      return [n.heading(heading(locale,reference,title)),n.drawing(400,height,ink)];
    }
  };
}
export default {
  sequence:diagram('Sequence',(rows,d)=>{
    const names=[], stack=[], bars=[], messages=[];
    function actor(name){
      if(!name)throw Error('Expected a participant name');
      if(!names.includes(name))names.push(name);
      return names.indexOf(name);
    }
    const active=id=>stack.filter(frame=>frame.b===id).length;
    let y=61;
    for(const row of rows){
      const result=/^return\s*:\s*(.+)$/.exec(row);
      if(result){
        const frame=stack.pop();
        if(!frame)throw Error('Return without an active call');
        frame.bottom=y;
        messages.push({a:frame.b,b:frame.a,from:frame.to,to:frame.from,
                       reply:true,text:result[1],y});
      }else{
        const m=/^(.+?)\s*(--?>|=>)\s*([^:]+?)\s*:\s*(.+)$/.exec(row);
        if(!m)throw Error('Expected a message, call or return');
        const a=actor(m[1].trim()), b=actor(m[3].trim());
        const call=m[2]==='=>';
        if(call && stack.length && stack[stack.length-1].b!==a)
          throw Error('Nested call must start at the active participant');
        const msg={a,b,from:active(a),to:active(b)+Number(call),reply:m[2]==='-->',text:m[4],y};
        if(call){
          stack.push(msg);
          bars.push(msg);
        }
        messages.push(msg);
      }
      const last=messages[messages.length-1];
      y+=last.a===last.b ? 52 : 34;
    }
    if(stack.length)throw Error('Missing return for call to '+names[stack[stack.length-1].b]);
    if(names.length>5)throw Error('At most five participants');
    const x=i=>names.length===1?200:Math.round(42+i*316/(names.length-1));
    const inward=id=>x(id)>200?-1:1;
    const center=(id,depth)=>x(id)+inward(id)*Math.max(0,depth-1)*5;
    const edge=(id,depth,dir)=>center(id,depth)+(depth?5*dir:0);
    const w=names.length===5?35:40, height=y-21;
    names.forEach((name,i)=>{
      d.push(['grid',x(i),31,x(i),height-2],['box',x(i)-w,3,x(i)+w,31],
             ['text',x(i),17,2*w-6,name]);
    });
    for(const bar of bars){
      const cx=center(bar.b,bar.to);
      d.push(['box',cx-5,bar.y+(bar.a===bar.b?18:0),cx+5,bar.bottom]);
    }
    for(const {a,b,from,to,reply,text,y} of messages){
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
      const tip=self?y+18:y, arrow=self?-dir:dir;
      if(self){
        const bend=x(a)+60*dir;
        stroke(start,y,bend,y);
        stroke(bend,y,bend,tip);
        stroke(bend,tip,end,tip);
        d.push(['text',x(a)+40*dir,y-11,66,text]);
      }else{
        stroke(start,y,end,y);
        d.push(['text',Math.round((start+end)/2),y-11,Math.abs(end-start)-8,text]);
      }
      d.push(['line',end-7*arrow,tip-4,end,tip],['line',end-7*arrow,tip+4,end,tip]);
    }
    return height;
  }),
  timing:diagram('Timing',(rows,d)=>{
    let length=0;
    const names=new Set();
    rows.forEach((row,i)=>{
      const m=/^([^:]+):\s*([01xXzZ \t]+)$/.exec(row);
      if(!m)throw Error('Expected signal: 01XZ');
      const bits=m[2].replace(/[ \t]/g,'').toUpperCase();
      if(!bits.length||bits.length>16||length&&bits.length!==length)
        throw Error('Signals require the same 1-16 time slots');
      if(names.has(m[1].trim()))throw Error('Duplicate signal');
      names.add(m[1].trim());
      length=bits.length;
      const y=28+i*33, x=j=>Math.round(74+j*320/length);
      if(!i)for(let j=0;j<=length;j++){
        d.push(['grid',x(j),19,x(j),rows.length*33+19]);
        if(j<length)d.push(['text',Math.round((x(j)+x(j+1))/2),9,18,String(j)]);
      }
      d.push(['text',34,y+8,65,m[1].trim()]);
      const high=y, low=y+17, floating=y+9;
      const level=bit=>bit==='1'?high:bit==='0'?low:floating;
      for(let j=0;j<length;j++){
        const bit=bits[j], prev=bits[j-1], left=x(j), right=x(j+1);
        // X spans both rails. The slot grid separates it from a floating trace.
        // Keep every slot within two strokes, even on a full 14 by 16 bus.
        if(j && bit!==prev && bit!=='X' && prev!=='X'){
          d.push(['line',left,level(prev),left,level(bit)]);
        }
        if(bit==='X'){
          d.push(['line',left,high,right,low],['line',left,low,right,high]);
        }else{
          d.push(['line',left,level(bit),right,level(bit)]);
        }
      }
    });
    return rows.length*33+22;
  })
};
