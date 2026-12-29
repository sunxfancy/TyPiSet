// Legacy bullets remain valid. Indentation alone defines nesting.
typiset.package('algorithms', {algorithm:{
    label:'Algorithm',counter:'algorithm',document:true,
    parse({title,body,reference,locale},n){
      const zh=locale==='zh-CN';
      const out=[n.heading(reference+(title?'. '+title:''))];
      let step=0,depth=-1;
      for(const [i,line] of body.split('\n').entries()){
        if(!line.trim())continue;
        const field=/^(in|out|input|output):\s*(.+)$/i.exec(line);
        if(field){
          out.push(n.text((/^in/i.test(field[1])?(zh?'输入：':'Input: '):(zh?'输出：':'Output: '))+field[2]));
          continue;
        }
        const [,space,code]=/^( *)(?:- )?(.+)$/.exec(line);
        const d=space.length/2;
        if(!Number.isInteger(d)||d>depth+1||d>7||code.includes('\t'))
          throw Error('Use two spaces per nesting level at body line '+(i+1));
        if(code.startsWith('//')){
          out.push(n.emphasis(code,d+1));
          continue;
        }
        depth=d;
        // Anchors label executable steps, never input fields or comments.
        const tag=/^#([\w:.-]{1,96}) +(\S.*)$/.exec(code);
        if(code.startsWith('#')&&(!tag||tag[2].startsWith('//')))
          throw Error('Expected #id followed by a step at body line '+(i+1));
        const row=n.step(++step+'.  '+(tag?tag[2]:code),d+1);
        out.push(tag?{...row,id:tag[1],reference:zh?reference+' 第 '+step+' 行':reference+', line '+step}:row);
      }
      if(!step)throw Error('Expected at least one step');
      return out;
    }
  }});
