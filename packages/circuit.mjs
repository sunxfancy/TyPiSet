import {heading} from './i18n.mjs';

export default {
  circuit:{
    label:'Circuit',counter:'circuit',document:true,
    parse({title,body,reference,form,locale},n){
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
          // Keep the minus horizontal even when the source is on a shunt.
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
  }
};
