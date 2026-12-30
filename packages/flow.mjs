import {heading} from './i18n.mjs';

// Layered graphs. Repeating a label reuses the same vertex.
export default {
  flow:{
    label:'Flow',counter:'flow',document:true,
    parse({title,body,reference,locale},n){
      const nodes=new Map(),edges=[];
      function vertex(text){
        const name=text.trim();
        if(!name||name.length>60)throw Error('Expected a node name (1-60 characters)');
        if(!nodes.has(name))nodes.set(name,{name,level:0,pending:0,out:[]});
        return nodes.get(name);
      }
      for(const row of body.trim().split(/\n+/)){
        const parts=row.split('->');
        if(parts.length<2)throw Error('Expected A -> B');
        let from=vertex(parts.shift());
        for(const item of parts){
          const [,label='',name]=/^(?:([^:]+):)?(.*)$/.exec(item);
          const to=vertex(name);
          if(edges.length>=48||from.out.includes(to))throw Error('Too many or duplicate edges');
          edges.push({from,to,label:label.trim()});
          from.out.push(to);to.pending++;from=to;
        }
      }
      const queue=[...nodes.values()].filter(v=>!v.pending);
      for(const a of queue)for(const b of a.out){
        b.level=Math.max(b.level,a.level+1);
        if(!--b.pending)queue.push(b);
      }
      if(queue.length!==nodes.size)throw Error('Flow contains a cycle');
      const layers=[];
      for(const v of queue)(layers[v.level]??=[]).push(v);
      if(layers.length>10||layers.some(row=>row.length>4))throw Error('Flow exceeds 10 levels or 4 columns');
      const draw=[];
      for(const [i,row] of layers.entries())row.forEach((v,j)=>{
        v.x=Math.round(400*(j+0.5)/row.length);v.y=22+i*76;
        v.w=Math.min(85,Math.floor(185/row.length));
      });
      for(const {from:a,to:b,label} of edges){
        if(b.level!==a.level+1)throw Error('Add an intermediate node to span levels');
        const y=a.y+38;
        draw.push(['line',a.x,a.y+17,a.x,y],['line',a.x,y,b.x,y],['arrow',b.x,y,b.x,b.y-17]);
        if(label)draw.push(['text',a.x===b.x?a.x+34:Math.round((a.x+b.x)/2),y-9,60,label]);
      }
      for(const v of queue){
        const decision=v.name.endsWith('?');
        draw.push([decision?'diamond':'box',v.x-v.w,v.y-17,v.x+v.w,v.y+17],
                  ['text',v.x,v.y,decision?v.w:2*v.w-8,v.name]);
      }
      return [n.heading(heading(locale,reference,title)),n.drawing(400,44+76*(layers.length-1),draw)];
    }
  }
};
