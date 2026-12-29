typiset.package('algorithms',{
  algorithm:{
    label:'Algorithm',counter:'algorithm',
    parse({title,body,reference},node){
      if(!body.trim())throw Error('Expected input, output or numbered steps');
      const out=[node.heading(reference+(title?'. '+title:''))];
      let step=0;
      for(const line of body.split('\n')){
        if(!line.trim())continue;
        const field=/^(in|out):\s+(.+)$/.exec(line);
        if(field)out.push(node.text((field[1]==='in'?'Input: ':'Output: ')+field[2]));
        else {
          const m=/^( *)(?:- )(.+)$/.exec(line);
          if(!m || m[1].length%2)throw Error('Use "- " for steps and two spaces per level');
          out.push(node.step(++step+'.  '+m[2],1+m[1].length/2));
        }
      }
      if(!step)throw Error('Expected at least one step');
      return out;
    }
  }
});
