typiset.module('listings',()=>({
  code:{
    label:'Listing',counter:'listing',document:true,
    parse({title,body,reference},n){
      if(!body.trim())throw Error('Expected source lines');
      const lines=body.replace(/\n$/,'').split('\n');
      const width=String(lines.length).length;
      const out=[n.heading(reference+(title?'. '+title:''))];
      lines.forEach((line,i)=>{
        const expanded=line.replaceAll('\t','    ');
        out.push(n.code(String(i+1).padStart(width)+'  '+expanded));
      });
      return out;
    }
  }
}));
