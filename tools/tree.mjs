import {bibSortFamily, formatBib} from '../packages/bibliography.mjs';
import {cite as citationLabel} from '../packages/citations.mjs';
import {readImage, readTag, scanInline, pinyinKey} from 'typiset:native';
// Build-time element tree. Text and executable callbacks never share a parser.
import {readRef} from '../packages/bibliography.mjs';
import {expandInline as expandCitations} from '../packages/citations.mjs';
import {expandInline as expandRefs} from '../packages/refs.mjs';
import {expandInline as expandListings, bracketListingLine} from '../packages/listings.mjs';
import {resolveLocale, t} from '../packages/i18n.mjs';

function safeHttps(href) {
  if (typeof href !== 'string' || href.length > 512 || !href.startsWith('https://')) return false;
  if (/[\s\\<>\"{}|^`]/.test(href) || /[^\x21-\x7e]/.test(href)) return false;
  const rest = href.slice(8);
  const host = rest.split(/[/?#]/)[0];
  if (!host || host.includes('@') || host.includes(':') || host.startsWith('.') || host.endsWith('.') ||
      host.includes('..') || !/[A-Za-z]/.test(host)) return false;
  const path = rest.slice(host.length).split(/[?#]/)[0];
  if (path.split('/').some(part => part === '.' || part === '..')) return false;
  return true;
}

import {compute, rules, styleFields} from './cascade.mjs';
export {style} from './cascade.mjs';

function check(ok,msg){if(!ok)throw Error(msg);}
export function tree(parts,labels,css,citationStyle,bibliography,chinese=false,options={}){
  const locale=resolveLocale(options.locale || (chinese?'zh-CN':'en'));
  const titles=options.titles || new Map();
  const names=options.names || new Map();
  const aliases=options.aliases || new Map();
  const seen=new Set();
  const seenNarrative=new Set();
  const seenShorten=new Set();
  const citeOptions=options.citeOptions || {};
  const bibStyle=options.bibStyle;
  for(const part of parts){
    if(!part.equationId)continue;
    const id=part.equationId;
    check(!labels.has(id),'line '+part.at+': duplicate equation label: '+id);
    labels.set(id,(chinese?'\u516c\u5f0f ':'Equation ')+part.equationNumber);
  }
  const rows=[], ids=new Set(labels.keys()), literalTitles=new Set(), kinds=new Map();
  function add(parent,tag,attributes={},text='',inline=false){
    const n={tag,attrs:attributes,parent,text,inline,counts:new Map(),children:[],index:1,ordinal:1};
    if(parent){
      n.index=parent.children.push(n);
      n.ordinal=(parent.counts.get(tag)||0)+1;
      parent.counts.set(tag,n.ordinal);
    }
    return n;
  }
  const root=add(null,'document',{lang:locale});
  let bibliographyTitle, cited=false;
  function classifyEquation(node,text){
    if(/\\begin\s*\{cases\}/.test(text))node.attrs.class='piecewise';
  }
  let table=false;let parent=root, para=null, group, env, display='', displayNode;
  const stack=[], lists=[], destinations=new Set();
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
    if(!Object.hasOwn(a,'id'))return;
    check(/^[-\w:.]{1,96}$/.test(a.id),'Invalid XML id '+a.id);
    check(!ids.has(a.id),'Duplicate anchor '+a.id);
    ids.add(a.id);labels.set(a.id,a.label||text||a.id);
    if(text)titles.set(a.id,text);
    const kindMatch = /^(Theorem|Lemma|Corollary|Proposition|Claim|Definition|Example|Figure|Table|Listing|Algorithm)\b/.exec(
      a.label || text || '');
    if (kindMatch) kinds.set(a.id, kindMatch[1]);
    a.ref=a.id;
  }
  const bookmarkAliases=new Map();
  for(const part of parts){
    if(!part.bookmarkPublicId) continue;
    const alias=part.bookmarkPublicId;
    bookmarkAliases.set(alias,part.bookmark);
    if(ids.has(alias)) continue;
    check(/^[-\w:.]{1,96}$/.test(alias),'Invalid bookmark alias '+alias);
    ids.add(alias);
    labels.set(alias,part.text||alias);
    titles.set(alias,part.text||'');
    destinations.add(alias);
  }
  for(const part of parts){
    let {text,at}=part;
    if(display){
      classifyEquation(displayNode,text);
      rows.push({raw:text});
      if(text.trimEnd().endsWith(display))display='';
      continue;
    }
    if(part.group){
      para=null;
      if(part.group!==group){
        if(part.group.anchor)destinations.add(part.group.anchor);
        group=part.group;
        const envTag=part.kind==='code'?'code':part.tag;
        env=add(parent,envTag,group.anchor?{id:group.anchor,ref:group.anchor}:{});
        if(part.styleClass)env.attrs.class=part.styleClass;
        env.packageGroup=true;
      }
      if(part.columns){
        check(Number.isInteger(part.columns) && part.columns>=1 && part.columns<=8,
              'line '+at+': invalid panel columns');
        check(!env.panelColumns || env.panelColumns===part.columns,
              'line '+at+': inconsistent panel columns');
        env.panelColumns=part.columns;
      }
      if(part.sub)destinations.add(part.sub);
      const attrs=part.sub?{id:part.sub,ref:part.sub}:{};
      if(part.highlight)attrs.class='highlight';
      if(part.numberedDisplay)attrs.class='numbered-display';
      if(part.leftAligned)attrs.class=[attrs.class,'left-aligned'].filter(Boolean).join(' ');
      const n=add(env,part.kind==='text'||part.kind==='emphasis'?'p':part.kind,attrs,text);
      if(n.tag==='equation')classifyEquation(n,text);
      // A parenthesized item after a display starts a new paragraph.
      if(n.tag==='p' && /^\([a-z]\)\s+/i.test(text))
        attrs.class=[attrs.class,'lettered-item'].filter(Boolean).join(' ');
      rows.push({n,prefix:part.prefix,at,opaque:part.opaque,packageNode:true});continue;
    }
    if(!text.startsWith('|'))table=false;
    if(text.startsWith('|')&&text.endsWith('|')){
      if(!table) {
        table=add(parent,'table');
      }
      const row=add(table, table.children.length ? 'tr' : 'thead');
      rows.push({n:row,rowText:text,at});para=null;continue;
    }
    if(text.startsWith('![')){
      const attrs={};
      if(part.imageId){
        attrs.id=part.imageId;
        identify(attrs,(chinese?'\u56fe ':'Figure ')+part.figureNumber);
        destinations.add(part.imageId);
      }
      const {caption,imagePath}=readImage(text,at);
      const n=add(parent,'figure',attrs,caption);
      rows.push({n,at,imagePath});para=null;continue;
    }
    if(text.startsWith('@ref ')){
      const bib=readRef(text.slice(4));
      if(article&&!bibliographyTitle){
        // This node owns styles only. Citation resolution decides whether
        // the heading and its entries belong in the final reading order.
        bibliographyTitle=add(root,'h2',{class:'bibliography'},chinese?'\u53c2\u8003\u6587\u732e':'References');
      }
      if(article&&/^[\w:.+-]{1,92}$/.test(bib.key))destinations.add('bib:'+bib.key);
      const n=add(root,'reference',{ref:bib.key,id:bib.key},bib.entry);
      rows.push({n,at,prefix:'@ref '+bib.key+' '});para=null;continue;
    }
    if(!text.trim()||/^@(article|page|ref|cite-style)\b/.test(text)){
      rows.push({raw:text});para=null;continue;
    }
    if(part.bookmark){
      const attrs={id:part.bookmark,ref:part.bookmark};
      identify(attrs,text);
      const n=add(parent,'p',attrs,text);
      n.target=destination(n);
      rows.push({raw:''},{n,at},{raw:''});para=null;continue;
    }
    if(part.bibPrint){
      const key=part.bibPrint;
      const set=part.bibPrintSet||'main';
      const blockId=set==='main'?key:'bib-'+set+'-'+key;
      const n=add(root,'p',{id:blockId,ref:key},text);
      n.target=destination(n);
      labels.set(key,text);
      rows.push({n,at},{raw:''});para=null;continue;
    }
    const note=article&&/^\[\^([\w.-]{1,90})\]:[ \t]+(\S.*)$/.exec(text);
    if(note){
      para=add(parent,'footnote',{ref:note[1]},note[2]);
      rows.push({raw:''},{n:para,at,prefix:'[^'+note[1]+']: '});
      continue;
    }
    // Only prose reaches this point. Keep list rows separate in the
    // line stream while preserving the list hierarchy for CSS selectors.
    const item=/^([ \t]*)([-+*]|([0-9]{1,9})[.)])[ \t]+(\S.*)$/.exec(text);
    if(item){
      const [,space,token,number,body]=item;
      let indent=0;
      for(const ch of space)indent+=ch==='\t'?4-indent%4:1;
      if(!para?.parent?.listDelimiter)lists.length=0;
      const previous=lists.at(-1);
      while(lists.length && lists.at(-1).indent>indent)lists.pop();
      let level=lists.at(-1);
      check(!previous || indent>=previous.indent || level?.indent===indent,
            'line '+at+': list indentation does not match an outer item');
      const delimiter=token.at(-1);
      if(level?.indent===indent && level.delimiter!==delimiter){
        lists.pop();
        level=null;
      }
      if(level?.indent!==indent){
        check(lists.length<8,'line '+at+': list nesting exceeds eight levels');
        const attrs=number?{start:String(Number(number))}:{};
        const container=add(lists.at(-1)?.last || parent,number?'ol':'ul',attrs);
        container.listDelimiter=delimiter;
        level={container,delimiter,indent,next:Number(number||0)};
        lists.push(level);
      }
      const ordinal=number?String(level.next++):'';
      const marker=number?ordinal+delimiter:'-';
      const attrs={};
      const value=number?body.replace(/\s+\{#([\w:.-]+)\}\s*$/,(_,id)=>{attrs.id=id;return '';}):body;
      // Only contiguous ordered ancestors contribute to a step's path.
      level.path=number && lists.at(-2)?.path ? lists.at(-2).path+'.'+ordinal : ordinal;
      if(attrs.id)identify(attrs,(chinese?'\u6b65\u9aa4 ':'Step ')+level.path);
      para=add(level.container,'li',attrs,marker+' '+value);
      para.listDepth=lists.length-1;
      level.last=para;
      para.target=destination(para)||destination(parent);
      rows.push({raw:''},{n:para,at});
      continue;
    }
    if(para?.parent?.listDelimiter && /^[ \t]/.test(text))text=text.trimStart();
    const start=text.search(/\S/);
    const element=readTag(text,at,start);
    if(!element && text.startsWith('</',start))throw Error('line '+at+': malformed XML close');
    if(element?.close){
      check(!text.slice(element.end).trim() && stack.at(-1)?.tag===element.name,
            'line '+at+': mismatched XML close '+element.name);
      parent=stack.pop().parent;para=null;rows.push({raw:''});continue;
    }
    if(element && element.name!=='ref' && !(element.name==='a'&&Object.hasOwn(element.attributes,'href'))){
      const {name:tag,attributes:a,single,end}=element;
      const tail=text.slice(end).trimEnd();
      const last=tail.indexOf('</'+tag);
      const close=last<0?null:readTag(text,at,end+last);
      if(!tail || (!single && close?.name===tag && close.end===end+tail.length)){
        const value=tail.slice(0,Math.max(last,0));
        identify(a,value);
        if(a.id && !a.label)literalTitles.add(a.id);
        const n=add(parent,tag,a,value);
        rows.push({raw:''});
        if(a.id)n.target=destination(n);
        if(tail){n.target=n.target||destination(n);rows.push({n,at});}
        else if(!single){
          check(stack.length<64,'line '+at+': XML nesting too deep');
          n.line=at;stack.push(n);parent=n;
        }else if(tag==='geometry'||tag==='newgeometry'||tag==='restoregeometry'){
          rows.push({n,at});
        }
        rows.push({raw:''});para=null;continue;
      }
    }
    const h=/^(#{1,6}) (.*)$/.exec(text), field=/^@(author|affiliation|keywords|abstract|running-left|running-right) (.*)$/.exec(text);
    let n,prefix='';
    if(h){
      const level=h[1].length;
      let title=h[2], a={};
      title=title.replace(/\s+\{#([\w:.-]+)\}$/,(_,id)=>{a.id=id;return '';});
      title=title.replace(/\s+\{\.([a-zA-Z_][\w-]*)\}$/,(_,name)=>{a.class=name;return '';});
      identify(a,title);
      if(a.id){
        literalTitles.add(a.id);
        titles.set(a.id,title);
        if(level>=2)kinds.set(a.id,level===2?'sectionName':'subsectionName');
      }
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
      const id=part.equationId;
      if(id)destinations.add(id);
      n=add(parent,'equation',id?{id,ref:id}:{},text);
      displayNode=n;
      classifyEquation(n,text);
    }else{
      const bracket = bracketListingLine(text);
      if (bracket) {
        para = null;
        const n = add(parent, 'code', {}, bracket);
        rows.push({
          n,
          at,
          prefix: '\x1ecode\tlistings.bracket\t\t0\t',
          packageNode: true,
        });
        continue;
      }
      if(para){
        const cjk=/[\u3000-\u30ff\u3400-\u9fff\uff00-\uffef]/;
        const join=cjk.test(para.text.at(-1))&&cjk.test(text[0])?'':' ';
        para.text+=join+text;continue;
      }
      para=add(parent,'p',{},text);para.target=destination(parent);
      rows.push({n:para,at,proseLine:at});continue;
    }
    para=null;rows.push({n,prefix,at});
  }
  check(!stack.length,'line '+stack.at(-1)?.line+': unclosed XML element '+stack.at(-1)?.tag);
  // Construct and validate inline children before any style hook can run.
  // Collect only actual inline citations. Opaque code and uncited database
  // records must not affect the visible year of another work.
  const groups=new Map(), works=new Map();
  function remember(id,child,end) {
    if(!works.has(id)) {
      const record=bibliography.get(id);
        const label=citationLabel([record],citationStyle,id,false,locale);
      if(!groups.has(label))groups.set(label,[]);
      const work={record,uses:[]};
      groups.get(label).push(work);
      works.set(id,work);
    }
    works.get(id).uses.push({child,end});
  }
  const earlyRules=rules(css);
  function transformText(text, mode){
    if(!mode || !text)return text;
    if(mode===1)return text.replace(/[a-z]/g,ch=>ch.toUpperCase());
    if(mode===2)return text.replace(/[A-Z]/g,ch=>ch.toLowerCase());
    return text.replace(/(^|[^A-Za-z])([a-z])/g,(_,a,ch)=>a+ch.toUpperCase());
  }
  // Flow rows capture inline content before the cascade. Apply the same
  // marker to that content and the node stored in the document tree.
  function listText(n,text){
    if(n.listDepth===undefined || n.parent.tag!=='ul' || !n.style?.listMarker)return text;
    const marker={disc:'•',circle:'◦',square:'▪'}[n.style.listMarker];
    return text.replace(/^- /,marker+' ');
  }
  const emit = rows.map(row=>{
    const {raw,n,imagePath,rowText,at,opaque,packageNode}=row;
    if(raw!==undefined)return ()=>[0,'',raw];
    const spans=[];
    let groupedYear=false, locator='';
    function render(id,value,tag='ref',args='',key=id) {
      if(!id && args && Object.hasOwn(args,'id')) {
        check(/^[-\w:.]{1,96}$/.test(args.id),'line '+at+': Invalid XML id');
        check(!ids.has(args.id),'line '+at+': Duplicate anchor '+args.id);
        ids.add(args.id);
      }
      // The year ends before the closing parenthesis. Grouped labels also
      // lose the opening parenthesis. Save this offset before adding pages.
      const yearEnd=value.length-1-(groupedYear?1:0);
      if(key==='bib:'+id && (groupedYear || locator)) {
        const prefix='[@'+id+']';
        if(groupedYear) {
          check(value.startsWith(prefix+'(')&&value.endsWith(')'), 'line '+at+': invalid citation label');
          value=prefix+value.slice(prefix.length+1,-1)+locator;
        } else if(citationStyle==='author-year') {
          value=value.slice(0,-1)+locator+')';
        } else {
          value=prefix.slice(0,-1)+locator+']';
        }
      }
      const child=add(n,tag,id?{target:id,ref:id}:(args||{}),value,true);
      if(key==='bib:'+id){
        cited=true;
        // Author-only labels have no year, so they stay out of suffix assignment.
        if(citationStyle==='author-year' && /\d{4}/.test(child.text))remember(id,child,yearEnd);
      }
      spans.push({child,key});
      return '\x0b'+(spans.length-1)+'\x0c';
    }
    function sectionNumbers(source){
      const items=source.slice(1,-1).split(',').map(item=>item.trim());
      check(items.length<=256,'line '+at+': too many section references');
      const unique=[...new Set(items)];
      return unique.map((item,i)=>{
        check(/^\u00a7[\w:.-]{1,96}$/.test(item),'line '+at+': invalid section reference');
        const id=item.slice(1);
        check(article&&destinations.has(id),'line '+at+': unknown section '+id);
        const token=render(id,'['+item+']');
        const span=spans.at(-1);
        span.child.attrs.format='number';
        span.section=i+1<unique.length?'+'+id:id;
        if(!i)return token;
        if(chinese)return '\u3001'+token;
        if(i+1<unique.length)return ', '+token;
        return (i===1?' and ':', and ')+token;
      }).join('');
    }
    function reference(id){
      check(labels.has(id),'line '+at+': unknown anchor '+id);
      return render(id,labels.get(id),'ref');
    }
    const prose = source => {
      try {
        return scanInline(source,at,false).map(({text:span,math}) => {
          if(math)return span;
          span=span.replace(/\[\u00a7[^\[\]]*\]/g,sectionNumbers);
          span = span.replace(/\\url\{(https:\/\/[^{}]+)\}/g, (_, href) => {
            check(safeHttps(href), 'line '+at+': invalid external link');
            return hyperlink(href, {href});
          }).replace(/\\href\{(https:\/\/[^{}]+|#|#[\w:.-]{1,96})\}\{([^{}]+)\}/g, (_, href, label) =>
            hyperlink(label, {href: href === '#' ? href : href}));
          span = expandListings(span);
          span = expandRefs(span, {labels, render, locale, literalTitles, titles, names, kinds});
          return expandCitations(span, {
            citationStyle, bibliography, locale, render, options: citeOptions, aliases, seen,
            seenNarrative, seenShorten,
            check(ok, msg) { if (!ok) throw Error('line '+at+': '+msg); }
          });
        }).join('');
      } catch (error) {
        if (String(error.message).startsWith('line ')) throw error;
        throw Error('line '+at+': '+error.message);
      }
    };
    // Delegate each item to the ordinary citation renderer. This preserves
    // first-use numbering, locale, CSS targets and one link per cited work.
    function groupedProse(source) {
      if(!source.includes('[@') && !source.includes('[+@'))return prose(source);
      const groups=/\[((?:[^\[\]@]{1,40}?\s+)?)(\+?@[^\[\]]+)\]/g;
      let out='', cursor=0, match;
      while((match=groups.exec(source))) {
        const raw=match[0];
        const inner=match[2];
        if(!/[,;]/.test(inner) || inner.includes('|'))continue;
        const prenote=(match[1]||'').trim();
        const items=inner.split(/;|,(?=\s*@)/);
        const narrative=inner.startsWith('+@');
        check(items.length<=256 && (!narrative || items.length===1),
              'line '+at+': invalid citation group');
        out+=prose(source.slice(cursor,match.index));
        const seen=new Set(), labels=[];
        groupedYear=citationStyle==='author-year' && !narrative;
        for(const item of items) {
          const trimmed=item.trim();
          const entry=/^(\+?@[\w:.+-]{1,92})(?:\s*,\s*(p{1,2})\.\s*([1-9]\d{0,6})(?:\s*[-\u2013]\s*([1-9]\d{0,6}))?)?$/.exec(trimmed);
          check(entry && (entry[1][0]==='+')===narrative, 'line '+at+': invalid citation group');
          const [,key,unit,first,last]=entry;
          if(unit) {
            check(last ? unit==='pp' && +last>+first : unit==='p',
                  'line '+at+': invalid page locator for '+key);
          }
          const suffix=unit?', '+unit+'. '+first+(last?'-'+last:''):'';
          if(seen.has(key+suffix))continue;
          seen.add(key+suffix);
          locator=suffix;
          labels.push(prose('['+key+']'));
          locator='';
        }
        let group=groupedYear?'('+labels.join('; ')+')':labels.join(', ');
        if(prenote)group=prenote+' '+group;
        out+=group;
        groupedYear=false;
        cursor=groups.lastIndex;
      }
      return out+prose(source.slice(cursor));
    }
    function hyperlink(label,attrs){
      const href=attrs.href;
      check(label.trim()&&typeof href==='string','line '+at+': invalid link');
      if(href.startsWith('#')){
        const id=href.slice(1);
        const ref=bookmarkAliases.get(id)||id;
        check(/^[\w:.-]{1,96}$/.test(id)&&(destinations.has(id)||labels.has(id)),
              'line '+at+': unknown internal link '+href);
        return render('',label,'a',{...attrs,target:ref,ref},ref);
      }
      check(safeHttps(href),'line '+at+': invalid external link');
      return render('',label,'a',attrs,href);
    }
    function linkedProse(source){
      if(!source.includes(']('))return groupedProse(source);
      check(!/\]\((?:http:|javascript:)/i.test(source),'line '+at+': invalid external link');
      // Scan only plain runs. Bound the target scan and retain balanced
      // parentheses in DOI suffixes. Native lowering validates the URL.
      let from=0, out='', open=-1;
      for(let i=0;i<source.length;++i){
        if(source[i]==='['){open=i;continue;}
        if(source[i]!==']'||open<0)continue;
        const start=open;
        open=-1;
        if(source[start-1]==='!'||
           !(source.startsWith('](https://',i)||source.startsWith('](#',i)))continue;
        const label=source.slice(start+1,i);
        check(label.trim()&&!/^[#@]/.test(label),'line '+at+': invalid link label');
        let end=i+2, depth=1;
        for(;end<source.length&&end-i<=514;++end){
          if(source[end]==='(')++depth;
          if(source[end]===')'&&!--depth)break;
        }
        check(!depth,'line '+at+': unclosed or oversized link');
        const href=source.slice(i+2,end);
        out+=groupedProse(source.slice(from,start))+hyperlink(label,{href});
        i=end;
        from=i+1;
      }
      return out+groupedProse(source.slice(from));
    }
    const rawText=['aligned','code','drawing','equation','reference'].includes(n.tag);
    // Keep row boundaries and math intact. Package and table content may
    // contain references and links, but is not a second XML document.
    const content=rowText??n.text;
    const plainRow=(rowText!==undefined||n.tag==='thead'||n.tag==='tr')&&!content.includes('[');
    const text=rawText || opaque||plainRow ? content : (packageNode||rowText!==undefined) ?
      scanInline(content,at,false).map(p=>p.math?p.text:linkedProse(p.text)).join('') :
      scanInline(n.text,at,true).map(part => {
        if(part.math)return part.text;
        if(part.reference)return reference(part.text);
        if(part.tag==='a'&&Object.hasOwn(part.attrs,'href'))
          return hyperlink(part.text,part.attrs);
        if(part.tag)return render('',part.text,part.tag,part.attrs);
        return linkedProse(part.text);
      }).join('');
    return ()=>{
      let source=n.tag==='reference'?n.text:listText(n,text);
      if(n.tag!=='reference'&&n.style?.transform)source=transformText(source,n.style.transform);
      const content=source.replace(/\x0b(\d+)\x0c/g,(_,index)=>{
        const {child,key}=spans[index];
        const value=spans[index].section?'\x0e'+spans[index].section+'\x0f':child.text;
        const family=child.style.fontFamily || n.style.fontFamily;
        const f=child.style.face || n.style.face || (family===2?0:1);
        const explicit=n.pending.some(r=>r.key==='face') && !child.pending.some(r=>r.key==='face');
        const painted=child.style.color!==undefined || child.style.decoration;
        const shown=!value ? value : painted
          ? '\x11'+f+(child.style.color===undefined?'------':child.style.color.toString(16).padStart(6,'0'))+(child.style.decoration?1:0)+value+'\x12'
          : (child.style.face&&(child.style.face!==n.style.face||explicit)?'\x02'+child.style.face+value+'\x03':value);
        return key&&(child.tag==='a'||destinations.has(key))?'\x04'+key+'\x05'+shown+'\x06':shown;
      });
      if(imagePath)return [n.nodeId,'','!['+content+imagePath];
      return [n.nodeId,(row.prefix||'')+(n.target||''),n.linkedEntry??content];
    };
  });
  // Resolve collisions before CSS hooks inspect the XML. Reformat entries
  // from structured data so matching digits in titles and URLs stay intact.
  for(const group of groups.values()) {
    if(group.length<2)continue;
    group.forEach((work,index)=>{
      let suffix='';
      for(let n=index+1;n>0;n=Math.floor((n-1)/26))
        suffix=String.fromCharCode(97+(n-1)%26)+suffix;
      work.suffix=suffix;
      for(const {child,end} of work.uses)
        child.text=child.text.slice(0,end)+suffix+child.text.slice(end);
    });
  }
  if(works.size)for(const {n} of rows) {
    if(n?.tag!=='reference')continue;
    const work=works.get(n.attrs.ref);
    if(work?.suffix)
      n.text=formatBib({...work.record,year:work.record.year+work.suffix},chinese,0,bibStyle||0,locale);
  }
  if(bibliographyTitle&&!cited){
    // Remove the synthetic heading before structural selectors and style
    // hooks run. Keep the original reference nodes in source order.
    const index=bibliographyTitle.index-1;
    root.children.splice(index,1);
    root.counts.set('h2',root.counts.get('h2')-1);
    if(!root.counts.get('h2'))root.counts.delete('h2');
    for(let i=index;i<root.children.length;++i){
      const sibling=root.children[i];
      --sibling.index;
      if(sibling.tag==='h2')--sibling.ordinal;
    }
    bibliographyTitle=null;
  }
  const list=earlyRules;
  const nodes=[];
  const memberSep='\u2029';
  function linkBibYear(record, text, bibNames, style) {
    const year=String(record.year)+(works.get(record.key)?.suffix || '');
    const probe=formatBib({...record,year:'\x10'},chinese,bibNames,style,locale);
    const at=probe.indexOf('\x10');
    if(at<0)return text;
    const slice=probe.slice(0,at)+year;
    const start=text.indexOf(slice);
    if(start<0)return text;
    const pos=start+at;
    return text.slice(0,pos)+'\x04bib:'+record.key+'\x05'+year+'\x06'+text.slice(pos+year.length);
  }
  function apply(n) {
    compute(n,list);
    if ((n.tag === 'abstract' || n.tag === 'keywords') && n.style.blockLabel) {
      const fallback = n.tag === 'abstract' ? (chinese ? '摘要' : 'Abstract')
                                            : (chinese ? '关键词' : 'Keywords');
      const label = n.style.fieldLabel ?? fallback;
      if (label) n.caption = add(n,'field-label',{},label);
    }
    if((n.tag==='tr'||n.tag==='thead') && n.parent?.tag==='table'){
      for(const key of ['size','color','background','columnSpan','floating','tableRowPadding','tableRuleGap',
                        'inset','insetRight','paddingLeft','paddingRight','paddingTop','paddingBottom',
                        'decoration','letterSpacing','fontFamily','borderWidth','borderColor','wordSpacing']){
        if(n.style[key]===undefined && n.parent.style[key]!==undefined)
          n.style[key]=n.parent.style[key];
      }
      const allowed=new Set(['size','color','background','columnSpan','floating','tableRowPadding','tableRuleGap',
                             'inset','insetRight','paddingLeft','paddingRight','paddingTop','paddingBottom',
                             'decoration','letterSpacing','fontFamily','borderWidth','borderColor','wordSpacing']);
      n.pending=[...n.parent.pending.filter(rule=>allowed.has(rule.key) &&
                   !n.pending.some(own=>own.key===rule.key && own.axis===rule.axis)),
                 ...n.pending];
    }
    if(n.tag==='reference' && bibliography.has(n.attrs.ref)){
      const record=bibliography.get(n.attrs.ref);
      const year=record.year+(works.get(record.key)?.suffix || '');
      const style=bibStyle ?? n.style.bibStyle;
      const format=value=>formatBib({...record,year:value},chinese,n.style.bibNames,style,locale);
      if(n.style.bibNames||n.style.bibStyle||bibStyle||locale!=='en')n.text=format(year);
      if(record.type==='set'&&record.members?.length&&n.text.includes(memberSep)){
        const parts=n.text.split(memberSep);
        const linked=[parts[0]];
        for(let i=0;i<record.members.length;i++){
          const member=record.members[i], part=parts[i+1];
          linked.push(member&&part?linkBibYear(member,part,n.style.bibNames,style):part||'');
        }
        n.text=linked.join(memberSep);
      }
      if(citationStyle==='author-year'&&works.has(record.key)&&destinations.has('bib:'+record.key)){
        // Mark the formatter's first year field, not digits in a title, DOI
        // or access date. Keep a repeated journal year as ordinary text.
        const marked=format('\x10');
        const at=marked.indexOf('\x10');
        if(at>=0&&marked.replaceAll('\x10',year)===n.text){
          n.linkedEntry=n.text.slice(0,at)+'\x04bib:'+record.key+'\x05'+year+'\x06'+n.text.slice(at+year.length);
        }
      }
      if(citeOptions.backref){
        const note=t(locale,'cited')+'\u2039cite:'+record.key+'\u203a';
        n.text=(n.text||'')+' '+note;
        if(n.linkedEntry)n.linkedEntry+=' '+note;
      }
    }
    n.text=listText(n,n.text);
    if(n.style?.transform){
      n.text=transformText(n.text,n.style.transform);
      if(n.linkedEntry){
        n.linkedEntry=n.linkedEntry.replace(/\x04[^\x05]*\x05|[^\x04\x05]+/g,
          part=>part.startsWith('\x04')?part:transformText(part,n.style.transform));
      }
    }
    n.nodeId=nodes.length;
    nodes.push([n.parent?.nodeId ?? 0,n.tag,n.text,+n.inline,
                Object.entries(n.attrs).flat(),styleFields(n)]);
    for(const child of n.children)apply(child);
  }
  apply(root);
  const title = root.children.find(child => child.tag === 'h1');
  if (!root.style.bibOrder && title?.style.bibOrder)
    root.style.bibOrder = title.style.bibOrder;
  void emit.map(line=>line());
  const setMembersOnly=new Set();
  if(works.size){
    for(const record of bibliography.values()){
      if(record.type!=='set'||!record.members?.length||!works.has(record.key))continue;
      for(const member of record.members)if(member?.key)setMembersOnly.add(member.key);
    }
    for(const row of rows){
      const key=row.n?.attrs?.ref;
      if(row.n?.tag==='reference'&&key&&setMembersOnly.has(key)&&row.prefix?.startsWith('@ref '))
        row.prefix='@ref-skip-order '+row.prefix.slice(5);
    }
  }
  let flow=rows.map((row,i)=>({row,line:[...emit[i](), row.at || 0]}));
  if(works.size){
    flow=flow.filter(({row})=>{
      const key=row.n?.attrs?.ref;
      if(key&&setMembersOnly.has(key)){
        const id=row.n?.attrs?.id;
        if(row.n?.tag==='p'&&typeof id==='string'&&id.startsWith('bib-'))return false;
      }
      return !(row.n?.tag==='reference'&&key&&!works.has(key));
    });
  }
  const order=rows.find(({n})=>n?.tag==='h1')?.n.style.bibOrder;
  if(order) {
    const slots=[], entries=[];
    flow.forEach(({row,line},i)=>{
      const n=row.n;
      if(n?.tag!=='reference')return;
      const id=n.attrs.ref, record=bibliography.get(id);
      const normalize=value=>order===2 ? pinyinKey(value).replace(/\s+/g,'') : value;
      const names=bibSortFamily(record,id) || n.text;
      const fields=record ? [normalize(names),record.sortyear || record.year,
        record.author,record.sorttitle || record.title,id] : [normalize(names)];
      slots.push(i);
      entries.push({key:fields.join('\x00').toLowerCase(),line});
    });
    entries.sort((a,b)=>a.key<b.key?-1:a.key>b.key?1:0);
    slots.forEach((slot,i)=>{flow[slot].line=entries[i].line;});
  }
  const outLines=[];
  for(const {row,line} of flow){
    const n=row.n;
    if ((row.prefix === '@abstract ' || row.prefix === '@keywords ') &&
        (n.style.fieldLabel != null || n.style.blockLabel)) {
      if (n.caption) outLines.push([n.caption.nodeId,'@field-label ',n.caption.text,0]);
      line[1]='@'+n.tag+'-text ';
      if (!n.style.blockLabel) line[2]=n.style.fieldLabel+line[2];
    }
    // Source position is build-only metadata. Joined and transformed text
    // is checked against the original line by the incremental compiler.
    if(row.proseLine && !row.n.style?.transform)line[4]=row.proseLine;
    outLines.push(line);
  }
  // A blank flow record binds the generated heading to its exact node.
  // User XML can have the same tag and class without becoming this title.
  if(bibliographyTitle)outLines.push([bibliographyTitle.nodeId,'','',0]);
  return [nodes,outLines];
}
