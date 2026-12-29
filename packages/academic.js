// Shared academic counters are local to the package.
(() => {
  function parse({title,body,reference,config}, node) {
    if(!body.trim())throw Error('Expected an indented body');
    const head=reference+(title?' ('+title+')':'')+'.';
    const out=[node.heading(head)];
    for(const part of body.split(/\n\s*\n/)){
      const text=part.trim().replace(/\s*\n\s*/g,' ');
      if(text.startsWith('$$') && text.endsWith('$$'))out.push(node.equation(text.slice(2,-2)));
      else if(text.startsWith('\\[')&&text.endsWith('\\]'))out.push(node.equation(text.slice(2,-2)));
      else out.push(node[config.style](text));
    }
    return out;
  }
  const make=(label,counter,style='text')=>({label,counter,style,scope:'section',parse});
  typiset.package('academic',{
    theorem:make('Theorem','theorem','emphasis'),
    lemma:make('Lemma','theorem','emphasis'),
    corollary:make('Corollary','theorem','emphasis'),
    proposition:make('Proposition','theorem','emphasis'),
    assumption:make('Assumption','assumption'),
    definition:make('Definition','definition'),
    example:make('Example','example'),
    remark:make('Remark',false),
    proof:make('Proof',false),
  });
})();
