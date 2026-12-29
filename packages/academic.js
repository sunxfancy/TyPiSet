// Shared academic counters are local to the package.
(() => {
  // A display can follow a paragraph immediately. Keep the ending mark
  // inside the last node, including when the proof ends with a display.
  function paragraphs(body, style) {
    const parts = [];
    let prose = [], equation = [], closing = '';
    function flush() {
      if (prose.length) parts.push({kind:style, text:prose.join(' ')});
      prose = [];
    }
    for (const line of body.split('\n')) {
      let text = line.trim();
      if (!closing && (text.startsWith('$$') || text.startsWith('\\['))) {
        flush();
        closing = text.startsWith('$$') ? '$$' : '\\]';
        text = text.slice(2).trim();
      }
      if (closing) {
        const end = text.endsWith(closing);
        if (end) text = text.slice(0,-2).trim();
        if (text) equation.push(text);
        if (end) {
          if (!equation.length) throw Error('Empty display equation');
          parts.push({kind:'equation', text:equation.join(' ')});
          equation = [];
          closing = '';
        }
      } else if (text) prose.push(text);
      else flush();
    }
    if (closing) throw Error('Expected closing ' + closing);
    flush();
    return parts;
  }

  function parse({title,body,reference,config,locale}, node, proof=false) {
    if (!body.trim()) throw Error('Expected an indented body');
    const head = locale==='zh-CN'
      ? reference + (title ? '（' + title + '）' : '') + (proof ? '：' : '')
      : reference + (title ? ' (' + title + ')' : '') + '.';
    const parts = paragraphs(body, config.style);
    if (proof) {
      const last = parts.at(-1);
      if (last.kind === 'equation') {
        if (!/\\(?:square|Box|blacksquare)(?:\s*\\label\{[^}]+\})?$/.test(last.text))
          last.text += '\\quad\\square';
      } else if (!/\\(?:square|Box|blacksquare)\s*(?:\$|\\\))$/.test(last.text)) {
        last.text += ' $\\square$';
      }
    }
    return [node.heading(head), ...parts.map(({kind,text}) => node[kind](text))];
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
    proof:{...make('Proof',false), parse:(input,node)=>parse(input,node,true)},
  });
})();
