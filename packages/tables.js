// Paste spreadsheet cells, pipe-separated rows, or simple comma-separated values.
typiset.module('tables', () => ({
  table: {
    label:'Table', counter:'table', document:true,
    parse({body,title,reference},n) {
      const lines=body.trim().split(/\n+/);
      const sep=['\t','|',','].find(s=>lines[0].includes(s));
      if(!sep || lines.length<2)throw Error('Expected a header and at least one data row');
      const rows=lines.map((line,i)=>{
        if(sep==='|')line=line.trim().replace(/^\||\|$/g,'');
        const cells=line.split(sep).map(c=>c.trim());
        if(cells.length<2||cells.length>16||cells.some(c=>c.includes('|'))||!cells.some(Boolean))
          throw Error('Invalid table row '+(i+1));
        return cells;
      });
      const cols=rows[0].length;
      const out=[n.heading(reference+(title?'. '+title:''))];
      for(const [i,cells] of rows.entries()){
        if(cells.length!==cols)throw Error('Row '+(i+1)+' needs '+cols+' columns');
        if(i===1&&cells.every(c=>/^-{3,}$/.test(c)))continue;
        out.push(n.row(cells,i===0));
      }
      if(out.length<3)throw Error('Missing data rows');
      return out;
    }
  }
}));
