// Coordinates are in a local viewport. Only geometry and labels reach the reader.
typiset.module('charts',()=>{
  function series(kind){
    return {label:'Chart',counter:'chart',document:true,
      parse({body,title,reference,readTable},n){
        const source=/^from\s+#([\w:.-]+?)\s*:\s*(.+?)\s*->\s*(.+)$/.exec(body.trim());
        let rows=body.trim().split(/\n+/);
        if(source){
          const [head,...data]=readTable(source[1]);
          const [x,y]=source.slice(2).map(key=>{
            const idx=head.indexOf(key);
            if(idx<0||idx!==head.lastIndexOf(key))throw Error('Expected one column named '+key);
            return idx;
          });
          rows=data.map(row=>{
            if(!row[x]||!/^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(row[y]))
              throw Error('Expected category and numeric value in #'+source[1]);
            return row[x]+': '+row[y];
          });
        }
        const points=rows.map(line=>{
          const m=/^(.+?)(?:\s*[:|,]\s*|\s+)([+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?)$/i.exec(line.trim());
          if(!m||!Number.isFinite(Number(m[2]))||Math.abs(Number(m[2]))>1e100)
            throw Error('Expected label: number in '+line);
          return [m[1].trim(),Number(m[2])];
        });
        if(points.length<(kind==='line'?2:1)||points.length>12)throw Error('Expected up to 12 categories and at least two points for a line');
        const values=points.map(p=>p[1]);
        const min=Math.min(0,...values), max=Math.max(0,...values);
        const rough=(max-min||1)/4, unit=10**Math.floor(Math.log10(rough));
        if(!unit)throw Error('Values too small to plot');
        const step=unit*[1,2,2.5,5,10].find(x=>x*unit>=rough);
        const low=Math.floor(min/step), high=Math.ceil((max||(!min?1:0))/step);
        const y=v=>Math.round(134-106*(v/step-low)/(high-low));
        const pitch=348/points.length, x=i=>Math.round(46+(i+.5)*pitch);
        const draw=[];
        const fmt=v=>String(Number(v.toPrecision(4)));
        for(let i=low;i<=high;i++){
          const v=step*i;
          draw.push(['grid',44,y(v),396,y(v)],['text',21,y(v),38,fmt(v)]);
        }
        draw.push(['line',44,y(0),396,y(0)]);
        if(kind==='line')for(let i=1;i<points.length;i++)
          draw.push(['line',x(i-1),y(values[i-1]),x(i),y(values[i])]);
        points.forEach(([name,v],i)=>{
          const w=Math.min(25,Math.round(pitch*.29)), mid=x(i), top=y(v);
          if(kind==='line')draw.push(['fill',mid-3,top-3,mid+3,top+3]);
          else if(v)draw.push(['fill',mid-w,Math.min(top,y(0)),mid+w,Math.max(top,y(0))]);
          draw.push(['text',mid,top+(v<0?11:-10),Math.floor(pitch)-3,fmt(v)],
                    ['text',mid,161,Math.floor(pitch)-3,name]);
        });
        return [n.heading(reference+(title?'. '+title:'')),n.drawing(400,174,draw)];
      }
    };
  }
  return {bars:series('bars'),line:series('line')};
});
