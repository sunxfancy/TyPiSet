// A registry belongs to one build and never survives into the reader.
(() => {
  const packages = new Set(), commands = new Map(), aliases = new Map();
  const reserved = new Set(['article','page','ref','author','affiliation','abstract','keywords','set']);
  const namePattern = /^[a-z][a-z0-9-]{0,47}$/;
  const check = (test, message) => { if (!test) throw new Error(message); };
  const plain = v => typeof v === 'string' && v.trim() && !/[\x00-\x1f]/.test(v);
  const node = (type,text,indent=0) => ({type,text,indent});
  const emit = Object.freeze({
    text: (text,indent) => node('text',text,indent),
    emphasis: (text,indent) => node('emphasis',text,indent),
    heading: text => node('heading',text),
    step: (text,indent=1) => node('step',text,indent),
    equation: tex => node('equation',tex),
  });
  function options(spec) {
    for (const [key,value] of Object.entries(spec)) {
      const ok = key==='label' ? plain(value) :
        key==='counter' ? value===false || (typeof value==='string' && namePattern.test(value)) :
        key==='scope' ? ['section','document'].includes(value) :
        key==='style' ? ['text','emphasis'].includes(value) : false;
      check(ok,'Invalid environment option '+key+'='+String(value));
    }
    return spec;
  }
  function register(pkg, definitions) {
    check(namePattern.test(pkg) && !packages.has(pkg),'Invalid or duplicate package '+pkg);
    const entries = Object.entries(definitions);
    check(entries.length,'Empty package '+pkg);
    for(const [name,spec] of entries) {
      check(namePattern.test(name) && !reserved.has(name),'Invalid or reserved command '+name);
      const {parse,...config}=spec;
      check(typeof parse==='function','Missing parser for '+pkg+'.'+name);
      const id=pkg+'.'+name;
      commands.set(id,{id,parse,config:options(config)});
      aliases.set(name,aliases.has(name)?null:id);
    }
    packages.add(pkg);
  }
  function lookup(name) {
    const id=commands.has(name)?name:aliases.get(name);
    check(id!==null,'Ambiguous @'+name+'; use @package.command');
    check(commands.has(id),'Unknown command @'+name);
    return commands.get(id);
  }
  function configure(name, config) {
    Object.assign(lookup(name).config,options(config));
  }
  function expand(markdown,css) {
    check(typeof markdown==='string','Build script must yield a Markdown string');
    check(!/[\x02\x03\x1d\x1e]/.test(markdown),'Reserved input character');
    const lines=markdown.split(/\r?\n/), parts=[], labels=new Map(), counts=new Map();
    let section=0, started=false, display='';
    const settings = new Set();
    for(let i=0;i<lines.length;i++){
      const line=lines[i], at=i+1;
      if(display){parts.push({text:line,at}); if(line.trimEnd().endsWith(display))display=''; continue;}
      if(line.startsWith('$$')||line.startsWith('\\[')){
        const end=line.startsWith('$$')?'$$':'\\]';
        if(!line.slice(2).trimEnd().endsWith(end))display=end;
      }
      if(/^## /.test(line))section++;
      const match=/^@([a-z][\w.-]*)(?:\s+(.*))?$/.exec(line);
      if(!match || (reserved.has(match[1]) && match[1]!=='set')){
        parts.push({text:line,at});continue;
      }
      const [,name,args='']=match;
      try{
        if(name==='set'){
          check(!started,'@set must precede package commands');
          const [target,...pairs]=args.trim().split(/\s+/);
          check(pairs.length,'Expected @set command key=value');
          for(const pair of pairs){
            const m=/^([a-z]+)=(.+)$/.exec(pair);
            check(m,'Invalid option '+pair);
            const key=lookup(target).id+'.'+m[1];
            check(!settings.has(key),'Duplicate option '+key);
            settings.add(key);
            configure(target,{[m[1]]:m[2]==='false'?false:m[2]});
          }
          continue;
        }
        started=true;
        const cmd=lookup(name);
        const config=Object.freeze({scope:'document',style:'text',...cmd.config});
        let title=args.trim(),anchor='';
        if(title.startsWith('#')){
          const m=/^#([\w:.-]{1,96})(?:\s+(.*))?$/.exec(title);
          check(m,'Invalid anchor '+title);
          anchor=m[1];title=m[2]||'';
          check(!labels.has(anchor),'Duplicate anchor '+anchor);
        }
        const body=[];
        while(i+1<lines.length){
          const next=lines[i+1];
          if(next.startsWith('  ')){body.push(next.slice(2));i++;}
          else if(next.startsWith('\t')){body.push(next.slice(1));i++;}
          else if(!next.trim()){body.push('');i++;}
          else break;
        }
        while(body.length&&!body[body.length-1].trim())body.pop();
        let number='';
        if(config.counter){
          const prefix=config.scope==='section'&&section?section+'.':'';
          const key=cmd.id.split('.')[0]+'/'+config.counter+'/'+config.scope+'/'+prefix;
          counts.set(key,(counts.get(key)||0)+1);
          number=prefix+counts.get(key);
        }
        const reference=[config.label,number].filter(Boolean).join(' ')||title;
        if(anchor){check(reference,'Anchor requires a label or title');labels.set(anchor,reference);}
        const input={title,body:body.join('\n'),anchor,number,reference,config,line:at};
        const nodes=cmd.parse(Object.freeze(input),emit);
        check(Array.isArray(nodes)&&nodes.length>0,'Parser must return a non-empty node array');
        for(const [index,item] of nodes.entries()){
          check(item && plain(item.text) && Object.hasOwn(emit,item.type) &&
            Number.isInteger(item.indent) && item.indent>=0 && item.indent<=8,'Invalid node '+index);
          const text=item.type==='equation'?'$$'+item.text+'$$':item.text;
          parts.push({at,text,group:input,tag:cmd.id.split('.')[1],kind:item.type,prefix:['\x1e'+item.type,cmd.id,index?'':anchor,item.indent,''].join('\t')});
        }
      }catch(error){throw new Error('line '+at+' @'+name+': '+error.message);}
    }
    return __tree(parts,labels,css);
  }
  globalThis.typiset=Object.freeze({...typiset,package:register,configure});
  globalThis.__expandDocument=expand;
})();
