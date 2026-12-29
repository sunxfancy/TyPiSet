// Build-time element tree. Text and executable callbacks never share a parser.
(() => {
  const hooks = new Map();
  function check(ok,msg){if(!ok)throw Error(msg);}
  globalThis.typiset=Object.freeze({...typiset,style(name,fn){
    check(/^[\w-]+$/.test(name)&&typeof fn==='function'&&!hooks.has(name),'Invalid style hook '+name);
    hooks.set(name,fn);
  }});
  const attr=/^\[([\w:-]+)(?:=(?:"([^"]*)"|'([^']*)'|([\w.:-]+)))?\]/;
  function selector(src){
    let score=[0,0,0], path=[];
    for(let token of src.trim().replace(/>/g,' > ').split(/\s+/)){
      if(token==='>'){check(path.length&&path.at(-1),src);path.push(null);continue;}
      const tests=[];
      const tag=/^([\w-]+|\*)/.exec(token);
      if(tag){
        if(tag[1]!=='*'){score[2]++;tests.push(n=>n.tag===tag[1]);}
        token=token.slice(tag[0].length);
      }
      while(token){
        const m=/^([#.])([\w-]+)/.exec(token), a=attr.exec(token);
        const nth=/^:nth-(child|of-type)\((\d+|odd|even)\)/.exec(token);
        if(m){
          if(m[1]==='#'){score[0]++;tests.push(n=>n.attrs.id===m[2]);}
          else {score[1]++;tests.push(n=>(n.attrs.class||'').split(/\s+/).includes(m[2]));}
        }else if(a){
          score[1]++;
          const v=a[2]??a[3]??a[4];
          tests.push(n=>Object.hasOwn(n.attrs,a[1])&&(v===undefined||n.attrs[a[1]]===v));
        }else if(nth){
          score[1]++;
          tests.push(n=>{
            const i=nth[1]==='child'?n.index:n.ordinal;
            return nth[2]==='odd'?i%2:nth[2]==='even'?!(i%2):i===Number(nth[2]);
          });
        }else throw Error('Unsupported selector '+src);
        token=token.slice((m||a||nth)[0].length);
      }
      path.push(n=>tests.every(f=>f(n)));
    }
    check(path.at(-1)&&path.length<=64,'Invalid selector '+src);
    function matches(n,i=path.length-1){
      if(!n||!path[i](n))return false;
      if(!i)return true;
      if(!path[i-1])return matches(n.parent,i-2);
      for(let p=n.parent;p;p=p.parent)if(matches(p,i-1))return true;
      return false;
    }
    return {matches,score};
  }
  function rules(css){
    const list=[];
    for(const [,selectors,body] of css.matchAll(/([^{}]+)\{([^{}]*)\}/g)){
      const props={};
      for(const d of body.split(';')){
        if(!d.trim())continue;
        const i=d.indexOf(':');
        props[d.slice(0,i).trim()]=d.slice(i+1).trim();
      }
      for(const s of selectors.split(','))list.push({...selector(s),props});
    }
    return list.sort((a,b)=>a.score[0]-b.score[0]||a.score[1]-b.score[1]||a.score[2]-b.score[2]);
  }
  function textColor(value){
    const v=String(value).toLowerCase();
    const names={black:0,silver:0xc0c0c0,gray:0x808080,grey:0x808080,white:0xffffff,
      maroon:0x800000,red:0xff0000,purple:0x800080,fuchsia:0xff00ff,green:0x008000,
      lime:0x00ff00,olive:0x808000,yellow:0xffff00,navy:0x000080,blue:0x0000ff,
      teal:0x008080,aqua:0x00ffff,orange:0xffa500,rebeccapurple:0x663399};
    if(Object.hasOwn(names,v))return names[v];
    if(/^#[\da-f]{3}$/.test(v))return parseInt(v.slice(1).replace(/./g,'$&$&'),16);
    if(/^#[\da-f]{6}$/.test(v))return parseInt(v.slice(1),16);
    const rgb=/^rgb\(\s*(\d{1,3})\s*,\s*(\d{1,3})\s*,\s*(\d{1,3})\s*\)$/.exec(v);
    if(rgb&&rgb.slice(1).every(c=>+c<256))return rgb.slice(1).reduce((n,c)=>256*n+(+c),0);
    throw Error('Unsupported text color '+value);
  }
  function compute(n,list){
    const props={};
    for(const rule of list)if(rule.matches(n))Object.assign(props,rule.props);
    const name=props['typiset-js'];
    if(name){
      check(hooks.has(name),'Missing style hook '+name);
      const result=hooks.get(name)(Object.freeze({tag:n.tag,attrs:Object.freeze({...n.attrs}),
        index:n.index,ordinal:n.ordinal,text:n.text||''}));
      check(result&&Object.getPrototypeOf(result)===Object.prototype,'Expected style object');
      Object.assign(props,result);
      delete props['typiset-js'];
    }
    const s={...n.parent?.style};
    for(const [k,v] of Object.entries(props)){
      if(k==='font-weight'&&['normal','bold'].includes(v))s.face=v==='bold'?2:1;
      else if(k==='font-style'&&['italic','normal'].includes(v))s.face=v==='italic'?3:1;
      else if(k==='color'&&!n.inline)s.color=textColor(v);
      else if(k==='text-indent'&&!n.inline&&/^(?:0|\d{1,3}pt)$/.test(v)){
        check(parseInt(v)<=100,'Invalid text-indent '+v);
        s.firstIndent=parseInt(v);
      }
      else if((k==='font-size'||k==='margin-left')&&/^\d{1,3}pt$/.test(v)&&!n.inline){
        const num=parseInt(v);
        check(k==='font-size'?num>=6&&num<=72:num<=256,'Invalid length '+v);
        s[k==='font-size'?'size':'inset']=num;
      }else throw Error('Unsupported style on '+n.tag+': '+k+'='+v);
    }
    n.style=s;
  }
  function attrs(raw){
    const out=Object.create(null);
    while(raw.trim()){
      const m=/^\s+([\w:-]+)\s*=\s*(?:"([^"]*)"|'([^']*)')/.exec(raw);
      check(m&&!Object.hasOwn(out,m[1]),'Invalid XML attributes '+raw);
      out[m[1]]=m[2]??m[3];raw=raw.slice(m[0].length);
    }
    return out;
  }
  globalThis.__tree=(parts,labels,css,citationStyle,bibliography,chinese=false)=>{
    const list=rules(css), rows=[], ids=new Set(labels.keys());
    function add(parent,tag,attributes={},text='',inline=false){
      const n={tag,attrs:attributes,parent,text,inline,counts:new Map(),children:[],index:1,ordinal:1};
      if(parent){
        n.index=parent.children.push(n);
        n.ordinal=(parent.counts.get(tag)||0)+1;
        parent.counts.set(tag,n.ordinal);
      }
      return n;
    }
    const root=add(null,'document');
    let table=false;let parent=root, para=null, group, env, display='';
    const stack=[], destinations=new Set();
    const article=chinese||parts.find(p=>p.text.trim())?.text==='@article';
    function destination(n){
      if(!n||!n.attrs.id||!/^[-\w:.]{1,96}$/.test(n.attrs.id))return '';
      const id=n.attrs.id;
      if(destinations.has(id))return '';
      destinations.add(id);
      return '\x07'+id+'\x08';
    }
    function identify(a,text){
      if(a.ref&&!a.id)a.id=a.ref;
      if(!a.id)return;
      check(!ids.has(a.id),'Duplicate anchor '+a.id);
      ids.add(a.id);labels.set(a.id,a.label||text||a.id);
      a.ref=a.id;
    }
    for(const part of parts){
      let {text,at}=part;
      if(display){
        rows.push({raw:text});
        if(text.trimEnd().endsWith(display))display='';
        continue;
      }
      if(part.group){
        para=null;
        if(part.group!==group){
          if(part.group.anchor)destinations.add(part.group.anchor);
          group=part.group;
          env=add(parent,part.tag,group.anchor?{id:group.anchor,ref:group.anchor}:{});
        }
        if(part.sub)destinations.add(part.sub);
        const n=add(env,part.kind==='text'||part.kind==='emphasis'?'p':part.kind,part.sub?{id:part.sub,ref:part.sub}:{},text);
        rows.push({n,prefix:part.prefix,at});continue;
      }
      if(!text.startsWith('|'))table=false;
      if(text.startsWith('|')&&text.endsWith('|')){
        if(!table)add(parent,'table');
        table=true;rows.push({raw:text});para=null;continue;
      }
      if(text.startsWith('!['))add(parent,'figure');
      const bib=/^@ref (\S+) (.+)$/.exec(text);
      if(bib){
        if(article&&/^[\w:.-]{1,92}$/.test(bib[1]))destinations.add('bib:'+bib[1]);
        const n=add(root,'reference',{ref:bib[1],id:bib[1]},bib[2]);
        rows.push({n,at,prefix:'@ref '+bib[1]+' '});para=null;continue;
      }
      if(!text.trim()||/^@(article|page|ref|cite-style)\b/.test(text)||/^!\[/.test(text)){
        rows.push({raw:text});para=null;continue;
      }
      const close=/^\s*<\/([\w:-]+)>\s*$/.exec(text);
      const open=/^\s*<([A-Za-z_][\w:-]*)([^<>]*?)>(.*)$/.exec(text);
      if(close){
        check(stack.length&&stack.at(-1).tag===close[1],'line '+at+': mismatched XML close');
        parent=stack.pop().parent;para=null;rows.push({raw:''});continue;
      }
      if(open&&open[1]!=='ref'&&(!open[3].trim()||open[3].trimEnd().endsWith('</'+open[1]+'>'))){
        const [,tag,raw,tail]=open;
        const single=raw.endsWith('/');
        const a=attrs(single?raw.slice(0,-1):raw);
        const value=tail.trimEnd().slice(0,-tag.length-3);
        identify(a,value);
        const n=add(parent,tag,a,value);
        rows.push({raw:''});
        if(tail.trim()){n.target=destination(n);rows.push({n,at});}
        else if(!single){check(stack.length<64,'XML nesting too deep');stack.push(n);parent=n;}
        rows.push({raw:''});para=null;continue;
      }
      const h=/^(#{1,6}) (.*)$/.exec(text), field=/^@(author|affiliation|keywords|abstract) (.*)$/.exec(text);
      let n,prefix='';
      if(h){
        const level=h[1].length;
        let title=h[2], a={};
        title=title.replace(/\s+\{#([\w:.-]+)\}$/,(_,id)=>{a.id=id;return '';});
        identify(a,title);
        while(parent.level>=level)parent=parent.parent;
        if(level>=2){
          parent=add(parent,level===2?'section':'subsection',a);
          parent.level=level;
        }
        n=add(parent,'h'+level,level===1?a:{},title);n.target=destination(level===1?n:parent);prefix=h[1]+' ';
      }else if(field){
        n=add(parent,field[1],{},field[2]);prefix='@'+field[1]+' ';
      }else if(text.startsWith('$$')||text.startsWith('\\[')){
        const end=text.startsWith('$$')?'$$':'\\]';
        if(!text.slice(2).trimEnd().endsWith(end))display=end;
        n=add(parent,'equation',{},text);
      }else{
        if(para){
          const cjk=/[\u3000-\u30ff\u3400-\u9fff\uff00-\uffef]/;
          const join=cjk.test(para.text.at(-1))&&cjk.test(text[0])?'':' ';
          para.text+=join+text;continue;
        }
        para=add(parent,'p',{},text);para.target=destination(parent);rows.push({n:para,at});continue;
      }
      para=null;rows.push({n,prefix,at});
    }
    check(!stack.length,'Unclosed XML element '+stack.at(-1)?.tag);
    function apply(n){compute(n,list);for(const child of n.children)apply(child);}
    apply(root);
    return rows.map(({raw,n,prefix='',at})=>{
      if(raw!==undefined)return raw;
      const {face=0,size=0,inset=0,color=-1,firstIndent=0}=n.style;
      const mark=size||face||inset||color!==-1||firstIndent?'\x1d'+[size,face,inset,color,firstIndent].join(' ')+'\t':'';
      function render(id,value,tag='ref',args='',key=id) {
        const child=add(n,tag,id?{target:id,ref:id}:attrs(args),value,true);
        compute(child,list);
        const f=child.style.face;
        const shown=value&&f&&f!==face?'\x02'+f+value+'\x03':value;
        return key&&destinations.has(key)?'\x04'+key+'\x05'+shown+'\x06':shown;
      }
      const text=['aligned','code','drawing','equation','reference','thead','tr'].includes(n.tag)?n.text:n.text.replace(
        /\$[^$]*\$|\\\(.*?\\\)|\[#[\w:.-]+(?:\s*,\s*#[\w:.-]+)+\]|\[(#|\+?@)([\w:.-]+)\]|<ref\s+target=["']([\w:.-]+)["']\s*\/>|<([a-zA-Z_][\w:-]*)([^<>]*)>([^<>]*)<\/\4>/g,
        (all,sigil,id,target,tag,args,value)=>{
          if(!id&&!target&&!tag){
            if(!all.startsWith('[#'))return all;
            try{return __smartRefs(all,labels,render,chinese);}
            catch(error){throw Error('line '+at+': '+error.message);}
          }
          if(id||target){
            id=id||target;
            if(sigil==='@'||sigil==='+@'){
              const narrative=sigil==='+@';
              if(citationStyle==='author-year'){
                const record=bibliography.get(id);
                check(record,'line '+at+': missing BibTeX record '+id);
                value='[@'+id+']'+__cite([record],citationStyle,id,narrative);
              }else{
                check(!narrative,'Narrative citations require @cite-style author-year');
                value=all;
              }
              return render(id,value,'ref','','bib:'+id);
            }
            else {check(labels.has(id),'line '+at+': unknown anchor '+id);
            tag='ref';value=labels.get(id);}
          }
          return render(id,value,tag,args);
        });
      return mark+prefix+(n.target||'')+text;
    }).join('\n');
  };
})();
