import {heading} from './i18n.mjs';

import {grammar} from '../tools/syntax-api.mjs';

// At odd multiples of pi/2, floating-point tan can return a huge finite
// value. Keep these poles out of automatic bounds as well as the path.
function tangent(x) {
  return Math.abs(Math.cos(x)) <= 4*Number.EPSILON ? NaN : Math.tan(x);
}

export function createGrammar() {
  const g = grammar()
    .atom('x', x=>x).atom('pi', ()=>Math.PI).atom('e', ()=>Math.E)
    .unary('-', 3, x=>-x).unary('+', 3, x=>x)
    .infix('+', 1, 'left', (a,b)=>a+b).infix('-', 1, 'left', (a,b)=>a-b)
    .infix('*', 2, 'left', (a,b)=>a*b).infix('/', 2, 'left', (a,b)=>a/b)
    .infix('^', 3, 'right', Math.pow);
  for (const name of ['sin','cos','tan','exp','log','sqrt','abs','log10'])
    g.call(name, 1, name === 'tan' ? tangent : Math[name]);
  return g;
}

const {expression} = createGrammar();
function bounds(s){
  const fields=s.split('..');
  if(fields.length!==2||fields.some(t=>!t.trim()))throw Error('Expected min..max');
  const [a,b]=fields.map(t=>expression(t)(NaN));
  if(!(a<b)||!Number.isFinite(b-a))throw Error('Expected increasing finite limits');
  return [a,b];
}
export default {plot:{label:'Plot',counter:'plot',document:true,
  parse({form,title,body,reference,locale},n){
    const ranges={},curves=[], labels={};
    for(const s of (form==='line'?title:body).split(/\n+/)){
      const line=s.trim();
      if(!line)continue;
      const axis=/^(xlabel|ylabel)\s*:\s*(.+)$/.exec(line);
      if(axis){
        if(labels[axis[1]])throw Error('Duplicate axis label');
        if(axis[2].length>48)throw Error('Axis label too long');
        labels[axis[1]]=axis[2];
        continue;
      }
      const m=/^([xy])\s*:\s*(.+)$/.exec(line);
      const exclude=/^exclude\s*:\s*(.*)$/.exec(line);
      if(exclude){
        const curve=curves[curves.length-1];
        if(!curve || curve.breaks)throw Error('Use one exclude list after a function');
        const fields=exclude[1].split(',');
        if(fields.length>32 || fields.some(t=>!t.trim()))throw Error('Expected 1 to 32 exclusions');
        curve.breaks=fields.map(t=>expression(t.trim())(NaN));
        if(new Set(curve.breaks).size!==fields.length)throw Error('Duplicate exclusion');
      }else if(m){
        if(ranges[m[1]])throw Error('Duplicate axis range');
        ranges[m[1]]=bounds(m[2]);
      }else{
        const source=line.replace(/^(?:y|f\(x\))\s*=\s*/,'');
        curves.push({source,fn:expression(source)});
      }
    }
    if(!curves.length||curves.length>2)throw Error('Expected one or two functions');
    const [a,b]=ranges.x||[-5,5], steps=192;
    const values=[];
    for(const c of curves){
      const breaks=c.breaks || [];
      if(breaks.some(x=>!(a<=x && x<=b)))throw Error('Exclusion outside plot domain');
      c.at=i=>i===steps ? b : a+(b-a)*(i/steps);
      c.samples=Array.from({length:steps+1},(_,i)=>{
        const x=c.at(i);
        return breaks.includes(x) ? NaN : c.fn(x);
      });
      const valid=c.samples.filter(Number.isFinite);
      if(!valid.length)throw Error('Function undefined on this domain');
      values.push(...valid);
    }
    let [lo,hi]=ranges.y||[Math.min(...values),Math.max(...values)];
    if(lo===hi){lo-=1;hi+=1;}
    if(!Number.isFinite(hi-lo)||hi<=lo)throw Error('Set a finite y range');
    const X=i=>Math.round(48+332*i/steps),Y=v=>Math.round(182-148*((v-lo)/(hi-lo)));
    const fmt=v=>String(Number(v.toPrecision(4)));
    const d=[];
    for(let i=0;i<=4;i++){
      const x=X(i*steps/4),y=182-37*i;
      d.push(['grid',x,34,x,182],['grid',48,y,380,y],
        ['text',x,195,40,fmt(a+(b-a)*i/4)],['text',22,y,41,fmt(lo+(hi-lo)*i/4)]);
    }
    if(lo<=0&&hi>=0)d.push(['line',48,Y(0),380,Y(0)]);
    if(a<=0&&b>=0){const x=X(-a/(b-a)*steps);d.push(['line',x,34,x,182]);}
    if(labels.xlabel)d.push(['text',214,210,160,labels.xlabel]);
    if(labels.ylabel)d.push(['text',118,22,70,labels.ylabel]);
    for(const [j,c] of curves.entries()){
      const offset=42+180*j;
      d.push(['text',offset+90,12,curves.length===1?175:147,c.source]);
      for(let k=0;k<3;k++)if(!j||k!==1)d.push(['line',offset-15+k*9,12,offset-6+k*9,12]);
      // Retain a longer chord when its error stays below half a viewport unit.
      // Split at non-finite samples, clipped points, and dash gaps.
      let drawn=0,chain=[];
      function flush(){
        for(let start=0;start+1<chain.length;){
          let end=start+1;
          for(let j=start+2;j<chain.length&&j<=start+16;j++){
            const [x0,y0]=chain[start],[x1,y1]=chain[j];
            const slope=(y1-y0)/(x1-x0);
            if(chain.slice(start+1,j).some(([x,y])=>Math.abs(y-y0-slope*(x-x0))>.4))break;
            end=j;
          }
          d.push(['line',...chain[start].map(Math.round),...chain[end].map(Math.round)]);
          start=end;
        }
        chain=[];
      }
      function segment(left,right,v,w,depth){
        if(!Number.isFinite(v)||!Number.isFinite(w)||Math.min(v,w)>hi||Math.max(v,w)<lo){
          flush();
          return;
        }
        // Refine sharp bends. A persistent jump must not become a vertical chord.
        const center=(left+right)/2, mid=c.fn(c.at(center));
        if(!Number.isFinite(mid)){flush();return;}
        if(Math.abs(mid-(v/2+w/2))>(hi-lo)/296){
          if(depth===0){flush();return;}
          segment(left,center,v,mid,depth-1);
          segment(center,right,mid,w,depth-1);
          return;
        }
        const point=(t,z)=>{
          const value=Math.max(lo,Math.min(hi,z));
          const f=z===value?t:(value-v)/(w-v);
          return [48+332*((left+(right-left)*f)/steps),182-148*((value-lo)/(hi-lo))];
        };
        if(!chain.length)chain.push(point(0,v));
        chain.push(point(1,w));
        if(w<lo||w>hi)flush();
        drawn++;
      }
      for(let i=1;i<=steps;i++){
        if((j&&i%6>=4)||c.breaks?.some(x=>c.at(i-1)<=x && x<=c.at(i))){
          flush();
          continue;
        }
        segment(i-1,i,c.samples[i-1],c.samples[i],5);
      }
      flush();
      if(!drawn)throw Error('No visible curve in this range');
    }
    return [n.heading(heading(locale,reference,form!=='line'?title:'')),
            n.drawing(400,labels.xlabel?220:208,d)];
  }
}};
