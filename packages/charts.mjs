// Coordinates are in a local viewport. Only geometry and labels reach the reader.
function series(kind){
  return {label:'Chart',counter:'chart',document:true,
    parse({body,title,reference,readTable,readTableGroups},n){
      const source=/^from\s+#([\w:.-]+?)\s*:\s*(.+?)\s*->\s*(.+)$/.exec(body.trim());
      let rows=body.trim().split(/\n+/);
      let comparison, tablePoints;
      if(source){
        const [head,...data]=readTable(source[1]);
        const groups=readTableGroups(source[1]);
        const qualified=groups?.map((group,i)=>group+'.'+head[i]) || [];
        function column(key){
          const names=head.includes(key)?head:qualified;
          const index=names.indexOf(key);
          if(index<0 || index!==names.lastIndexOf(key))
            throw Error('Expected one column named '+key+' in #'+source[1]);
          return index;
        }
        const x=column(source[2]), select=source[3].trim();
        const keys=head.includes(select)||qualified.includes(select)
          ? [select] : select.split(',').map(name=>name.trim());
        if(keys.length>2 || keys.some(key=>!key))throw Error('Expected one or two value columns');
        const indices=keys.map(column);
        if(new Set(indices).size!==indices.length)throw Error('Duplicate series column');
        const series=indices.map(index=>data.map(row=>{
          if(!row[x]||!/^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(row[index]))
            throw Error('Expected category and numeric value in #'+source[1]);
          const value=Number(row[index]);
          if(!Number.isFinite(value)||Math.abs(value)>1e100)throw Error('Chart value out of range');
          return value;
        }));
        tablePoints=data.map((row,i)=>[row[x],series[0][i]]);
        if(keys.length===2)comparison={keys,values:series[1]};
      }
      const points=tablePoints || rows.map(line=>{
        const m=/^(.+?)(?:\s*[:|,]\s*|\s+)([+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?)$/i.exec(line.trim());
        if(!m||!Number.isFinite(Number(m[2]))||Math.abs(Number(m[2]))>1e100)
          throw Error('Expected label: number in '+line);
        return [m[1].trim(),Number(m[2])];
      });
      if(points.length<(kind==='line'?2:1)||points.length>12)throw Error('Expected up to 12 categories and at least two points for a line');
      const values=points.map(p=>p[1]);
      const extent=comparison?values.concat(comparison.values):values;
      const min=Math.min(0,...extent), max=Math.max(0,...extent);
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
      if(comparison){
        // Shared scale and distinct silhouettes survive grayscale printing.
        const datasets=[values,comparison.values];
        if(kind==='line')for(const data of datasets){
          for(let i=1;i<data.length;i++)
            draw.push(['line',x(i-1),y(data[i-1]),x(i),y(data[i])]);
        }
        // Paint the smaller solid marker last so ties remain visible.
        for(const k of (kind==='line'?[1,0]:[0,1])){
          const data=datasets[k];
          const mark=k?'box':'fill';
          const keyX=54+178*k;
          draw.push([mark,keyX-5,178,keyX+5,188],
                    ['text',keyX+84,183,148,comparison.keys[k]]);
          data.forEach((value,i)=>{
            const mid=x(i), top=y(value);
            if(kind==='line'){
              const r=k?5:3;
              draw.push([mark,mid-r,top-r,mid+r,top+r]);
            }else if(top!==y(0)){
              const width=Math.min(28,Math.floor(pitch*.36));
              const left=mid+(k?1:-width-1);
              draw.push([mark,left,Math.min(y(0),top),left+width,Math.max(y(0),top)]);
            }
            if(!k)draw.push(['text',mid,158,Math.floor(pitch)-3,points[i][0]]);
          });
        }
      }else{
        if(kind==='line')for(let i=1;i<points.length;i++)
          draw.push(['line',x(i-1),y(values[i-1]),x(i),y(values[i])]);
        points.forEach(([name,v],i)=>{
          const w=Math.min(25,Math.round(pitch*.29)), mid=x(i), top=y(v);
          if(kind==='line')draw.push(['fill',mid-3,top-3,mid+3,top+3]);
          else if(v)draw.push(['fill',mid-w,Math.min(top,y(0)),mid+w,Math.max(top,y(0))]);
          draw.push(['text',mid,top+(v<0?11:-10),Math.floor(pitch)-3,fmt(v)],
                    ['text',mid,161,Math.floor(pitch)-3,name]);
        });
      }
      return [n.heading(reference+(title?'. '+title:'')),n.drawing(400,comparison?198:174,draw)];
    }
  };
}
export default {bars:series('bars'),line:series('line')};
