typiset.module('plot',()=>{
  // Fixed grammar with right-associative powers. Never evaluate manuscript JS.
  const funcs={sin:Math.sin,cos:Math.cos,tan:Math.tan,exp:Math.exp,log:Math.log,
               sqrt:Math.sqrt,abs:Math.abs,log10:Math.log10};
  function expression(src){
    const tokens=src.match(/(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?|[a-z][a-z0-9]*|\S/gi)||[];
    if(tokens.length>96)throw Error('Expression too long');
    let pos=0;
    const take=s=>tokens[pos]===s&&++pos;
    function parse(min=0){
      let left;
      if(take('-')){const arg=parse(3);left=x=>-arg(x);}
      else if(take('+'))left=parse(3);
      else if(take('x'))left=x=>x;
      else if(take('pi'))left=()=>Math.PI;
      else if(take('e'))left=()=>Math.E;
      else if(tokens[pos]==='('||Object.hasOwn(funcs,tokens[pos])){
        const fn=tokens[pos]==='('?v=>v:funcs[tokens[pos++]];
        if(!take('('))throw Error('Expected (');
        const arg=parse();
        if(!take(')'))throw Error('Expected )');
        left=x=>fn(arg(x));
      }else{
        const value=Number(tokens[pos++]);
        if(!Number.isFinite(value))throw Error('Expected a number, x, or known function');
        left=()=>value;
      }
      for(;;){
        const op=tokens[pos], prec=({'+':1,'-':1,'*':2,'/':2,'^':3})[op];
        if(!Number.isInteger(prec)||prec<min)break;
        pos++;
        const a=left,b=parse(prec+(op==='^'?0:1));
        left=x=>{
          const u=a(x),v=b(x);
          switch(op){
            case '+':return u+v;
            case '-':return u-v;
            case '*':return u*v;
            case '/':return u/v;
            case '^':return u**v;
          }
        };
      }
      return left;
    }
    const result=parse();
    if(pos!==tokens.length)throw Error('Unexpected token '+tokens[pos]);
    return result;
  }
  function bounds(s){
    const fields=s.split('..');
    if(fields.length!==2||fields.some(t=>!t.trim()))throw Error('Expected min..max');
    const [a,b]=fields.map(t=>expression(t)(NaN));
    if(!(a<b)||!Number.isFinite(b-a))throw Error('Expected increasing finite limits');
    return [a,b];
  }
  return {plot:{label:'Plot',counter:'plot',document:true,
    parse({form,title,body,reference},n){
      const ranges={},curves=[];
      for(const s of (form==='line'?title:body).split(/\n+/)){
        const line=s.trim();
        if(!line)continue;
        const m=/^([xy])\s*:\s*(.+)$/.exec(line);
        if(m){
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
        c.samples=Array.from({length:steps+1},(_,i)=>c.fn(a+(b-a)*i/steps));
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
        for(let i=1;i<=steps;i++){
          const v=c.samples[i-1],w=c.samples[i];
          if(!Number.isFinite(v)||!Number.isFinite(w)||Math.min(v,w)>hi||Math.max(v,w)<lo){flush();continue;}
          const mid=c.fn(a+(b-a)*(i-.5)/steps);
          if(!Number.isFinite(mid)||Math.abs(mid-(v/2+w/2))>(hi-lo)*.25){flush();continue;}
          const point=(t,z)=>{
            const value=Math.max(lo,Math.min(hi,z));
            const f=z===value?t:(value-v)/(w-v);
            return [48+332*((i-1+f)/steps),182-148*((value-lo)/(hi-lo))];
          };
          if(j&&i%6>=4){flush();continue;}
          if(!chain.length)chain.push(point(0,v));
          chain.push(point(1,w));
          if(w<lo||w>hi)flush();
          drawn++;
        }
        flush();
        if(!drawn)throw Error('No visible curve in this range');
      }
      return [n.heading(reference+(form!=='line'&&title?'. '+title:'')),n.drawing(400,208,d)];
    }
  }};
});
