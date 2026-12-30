import {heading} from './i18n.mjs';

// Bound the tick count even when the data are nearly constant at a large offset.
function numericAxis(values, start, end) {
  let min = Math.min(...values), max = Math.max(...values);
  if (min === max) {
    const radius = Math.abs(min) * .1 || 1;
    min -= radius;
    max += radius;
  }
  const rough = (max - min) / 4;
  const unit = 10 ** Math.floor(Math.log10(rough));
  const step = unit * [1, 2, 2.5, 5, 10].find(factor => factor * unit >= rough);
  const low = Math.floor(min / step), high = Math.ceil(max / step);
  if (!Number.isSafeInteger(low) || !Number.isSafeInteger(high) || high <= low || high-low > 6)
    throw Error('Scatter range requires rescaling');
  const ticks = Array.from({length:high-low+1}, (_,i) => (low+i)*step);
  const names = ticks.map(value => String(Number(value.toPrecision(10))));
  if (new Set(names).size !== names.length) throw Error('Scatter ticks require rescaling');
  const project = value => Math.round(start + (end-start)*(value/step-low)/(high-low));
  return {project, ticks:ticks.map((v,i) => [project(v), names[i]])};
}

function logAxis(values, start, end) {
  if (values.some(value => !(value > 0)))
    throw Error('Logarithmic scatter coordinates must be positive');
  const logs = values.map(value => Math.log10(value));
  let low = Math.min(...logs), high = Math.max(...logs);
  if (low === high) {
    if (Math.min(...values) !== Math.max(...values)) throw Error('Scatter range requires rescaling');
    low -= 1;
    high += 1;
  }
  const narrow = high-low < 1;
  if (!narrow) {
    low = Math.floor(low);
    high = Math.ceil(high);
  }
  const count = narrow ? 4 : Math.min(5, high-low);
  const position = exponent => Math.round(start + (end-start)*(exponent-low)/(high-low));
  const ticks = Array.from({length:count+1}, (_,i) => {
    const exponent = low + (narrow ? i*(high-low)/count : Math.round(i*(high-low)/count));
    const label = !narrow && Math.abs(exponent)>3 ? '1e'+exponent
      : String(Number((10 ** exponent).toPrecision(4)));
    return [position(exponent), label];
  });
  if (new Set(ticks.map(t => t[1])).size !== ticks.length)
    throw Error('Scatter ticks require rescaling');
  return {project:value => position(Math.log10(value)), ticks};
}

function scatter(points, comparison, n, scale) {
  const xs = points.map(([token]) => {
    const value = Number(token);
    if (!/^[+-]?(?:\d+\.?\d*|\.\d+)(?:e[+-]?\d+)?$/i.test(token) ||
        !Number.isFinite(value) || Math.abs(value)>1e100)
      throw Error('Expected numeric scatter coordinate: '+token);
    return value;
  });
  const ys = points.map(point => point[1]);
  const horizontal = scale === 'log-x' || scale === 'log-log' ? logAxis : numericAxis;
  const vertical = scale === 'log-y' || scale === 'log-log' ? logAxis : numericAxis;
  const x = horizontal(xs, 64, 368);
  const y = vertical(comparison ? ys.concat(comparison.values) : ys, 158, 16);
  const draw = [];
  for (const [pos,label] of x.ticks)
    draw.push(['grid',pos,16,pos,158], ['text',pos,174,48,label]);
  for (const [pos,label] of y.ticks)
    draw.push(['grid',64,pos,368,pos], ['text',29,pos,54,label]);
  draw.push(['line',64,16,64,158], ['line',64,158,368,158]);
  function marks(values, kind, radius) {
    values.forEach((v,i) => {
      const a=x.project(xs[i]), b=y.project(v);
      draw.push([kind,a-radius,b-radius,a+radius,b+radius]);
    });
  }
  if (comparison) {
    marks(comparison.values,'diamond',6);
    draw.push(['fill',55,195,63,203], ['text',140,199,142,comparison.keys[0]],
              ['diamond',224,193,236,205], ['text',310,199,142,comparison.keys[1]]);
  }
  marks(ys,'fill',3);
  return n.drawing(400,comparison ? 214 : 188,draw);
}

// Coordinates are in a local viewport. Only geometry and labels reach the reader.
function series(kind){
  return {label:'Chart',counter:'chart',document:true,
    parse({body,title,reference,readTable,readTableGroups,locale},n){
      let scale = 'linear';
      if (kind === 'scatter' && /^scale\s*:/i.test(body.trim())) {
        const lines = body.trim().split('\n');
        scale = lines.shift().split(/^[^:]*:/)[1].trim().toLowerCase();
        if (!['linear','log-x','log-y','log-log'].includes(scale))
          throw Error('Expected scatter scale: linear, log-x, log-y or log-log');
        body = lines.join('\n');
      }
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
      if(kind==='scatter'){
        if(!points.length || points.length>200) throw Error('Expected 1 to 200 scatter points');
        return [n.heading(heading(locale,reference,title)),scatter(points,comparison,n,scale)];
      }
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
      return [n.heading(heading(locale,reference,title)),n.drawing(400,comparison?198:174,draw)];
    }
  };
}
export default {bars:series('bars'),line:series('line'),scatter:series('scatter')};
