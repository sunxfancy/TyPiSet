import {heading, stepReference, t} from './i18n.mjs';

// Legacy bullets remain valid. Indentation alone defines nesting.
export default {
  algorithm:{
    label:'Algorithm',counter:'algorithm',document:true,
    parse({title,body,reference,locale},n){
      const out=[n.heading(heading(locale,reference,title))];
      let step=0,depth=-1;
      for(const [i,line] of body.split('\n').entries()){
        if(!line.trim())continue;
        const field=/^(in|out|input|output):\s*(.+)$/i.exec(line);
        if(field){
          out.push(n.text(t(locale,/^in/i.test(field[1])?'Input':'Output')+field[2]));
          continue;
        }
        const named=/^(procedure|function)\s+([A-Za-z][\w]{0,47})\((.*)\)\s*$/i.exec(line.trim());
        if(named){
          if(/^\s/.test(line))throw Error('Write a procedure or function at the outer level');
          const kind=named[1][0].toUpperCase()+named[1].slice(1).toLowerCase();
          out.push(n.emphasis(kind+' '+named[2]+'('+named[3].trim()+')'));
          depth=0;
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
        out.push(tag?{...row,id:tag[1],reference:stepReference(locale,reference,step)}:row);
      }
      if(!step)throw Error('Expected at least one step');
      return out;
    }
  }
};
