// Legacy bullets remain valid. Indentation alone defines nesting.
typiset.package('algorithms', {algorithm:{
    label:'Algorithm',counter:'algorithm',document:true,
    parse({title,body,reference},n){
      const out=[n.heading(reference+(title?'. '+title:''))];
      let step=0,depth=-1;
      for(const [i,line] of body.split('\n').entries()){
        if(!line.trim())continue;
        const field=/^(in|out|input|output):\s*(.+)$/i.exec(line);
        if(field){
          out.push(n.text((/^in/i.test(field[1])?'Input: ':'Output: ')+field[2]));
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
        out.push(n.step(++step+'.  '+code,d+1));
      }
      if(!step)throw Error('Expected at least one step');
      return out;
    }
  }});
