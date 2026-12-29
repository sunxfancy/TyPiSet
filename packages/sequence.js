typiset.module('sequence', () => {
  function diagram(label, draw) {
    return { label, counter:label.toLowerCase(), document:true,
      parse({title,body,reference},n) {
        const rows=body.trim().split(/\n+/).map(s=>s.trim());
        if(!body.trim() || rows.length>14)throw Error('Expected 1-14 lines');
        const ink=[];
        const height=draw(rows,ink);
        return [n.heading(reference+(title?'. '+title:'')),n.drawing(400,height,ink)];
      }
    };
  }
  return {
    sequence:diagram('Sequence',(rows,d)=>{
      const names=[];
      function actor(name){
        if(!names.includes(name))names.push(name);
        return names.indexOf(name);
      }
      const messages=rows.map(row=>{
        const m=/^(.+?)\s*(--?>)\s*([^:]+?)\s*:\s*(.+)$/.exec(row);
        if(!m)throw Error('Expected Client -> Server: request');
        const a=actor(m[1].trim()), b=actor(m[3].trim());
        if(a===b)throw Error('Expected two different participants');
        return {a,b,reply:m[2]==='-->',text:m[4]};
      });
      if(names.length>5)throw Error('At most five participants');
      const x=i=>Math.round(42+i*316/(names.length-1));
      const w=names.length===5?35:40, height=40+rows.length*34;
      names.forEach((name,i)=>{
        d.push(['grid',x(i),31,x(i),height-2],['box',x(i)-w,3,x(i)+w,31],
               ['text',x(i),17,2*w-6,name]);
      });
      messages.forEach(({a,b,reply,text},i)=>{
        const y=61+i*34, start=x(a), end=x(b), dir=Math.sign(end-start);
        if(reply){
          for(let p=0;p<Math.abs(end-start);p+=13)
            d.push(['line',start+p*dir,y,start+Math.min(p+7,Math.abs(end-start))*dir,y]);
        }else d.push(['line',start,y,end,y]);
        d.push(['line',end-7*dir,y-4,end,y],['line',end-7*dir,y+4,end,y],
               ['text',Math.round((start+end)/2),y-11,Math.abs(end-start)-8,text]);
      });
      return height;
    }),
    timing:diagram('Timing',(rows,d)=>{
      let length=0;
      const names=new Set();
      rows.forEach((row,i)=>{
        const m=/^([^:]+):\s*([01 ]+)$/.exec(row);
        if(!m)throw Error('Expected signal: 0101');
        const bits=m[2].replaceAll(' ','');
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
        let prev;
        for(let j=0;j<length;j++){
          const level=bits[j]==='1'?y:y+17;
          if(j&&level!==prev)d.push(['line',x(j),prev,x(j),level]);
          d.push(['line',x(j),level,x(j+1),level]);prev=level;
        }
      });
      return rows.length*33+22;
    })
  };
});
