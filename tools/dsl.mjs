import {readHeader, readOptions, hasEquationLabel, readEquationLabel} from 'typiset:native';
import {grammar} from './syntax-api.mjs';
// A registry belongs to one build and never survives into the reader.
import {loadPackage} from 'typiset:native';
import {builtins, preloaded} from '../packages/index.mjs';
import {bibStyles, formatBib, readBib, readRef, sortBibKeys} from '../packages/bibliography.mjs';
import {readCiteOptions, readCiteStyle} from '../packages/citations.mjs';
import {findLocale, label, registerLocales} from '../packages/i18n.mjs';
import {layoutLanguage} from './cascade.mjs';
import {expandSpans} from '../packages/tables.mjs';
import {math} from './math-api.mjs';
import {style, tree} from './tree.mjs';

const packages = new Set(), commands = new Map(), aliases = new Map();
const reserved = new Set(['article','page','ref','author','affiliation','abstract','keywords','running-left','running-right','set','import','document']);
const namePattern = /^[a-z][a-z0-9-]{0,47}$/;
const check = (test, message) => { if (!test) throw new Error(message); };
const plain = v => typeof v === 'string' && v.trim() && !/[\x00-\x1f]/.test(v);
const plainCode = v => typeof v === 'string' && v.trim() && !/[\x00-\x1e]/.test(v);
const bibPlain = v => typeof v === 'string' && v.trim() && !/[\x00-\x08\x0b-\x1c]/.test(v);
const node = (type,text,indent=0) => ({type,text,indent});
const emit = Object.freeze({
  text: (text,indent) => node('text',text,indent),
  emphasis: (text,indent) => node('emphasis',text,indent),
  heading: text => node('heading',text),
  step: (text,indent=1) => node('step',text,indent),
  row(cells,header=false,grid='') {
    check(Array.isArray(cells)&&cells.length>=2&&cells.length<=16&&
      cells.every(c=>typeof c==='string'&&!c.includes('|')),'Invalid cells');
    return {...node(header?'thead':'tr','|'+cells.join('|')+'|'),grid};
  },
  drawing(width,height,items,{graphic=null,crop=null,plotInset=null}={}) {
    check(Array.isArray(items)&&items.every(op=>Array.isArray(op)&&
      op.every(v=>Number.isInteger(v)||typeof v==='string'&&!/[|$\x00-\x1f]|\[@/.test(v))),
      'Invalid drawing argument');
    const header=graphic?[width,height,...plotInset].join(' '):width+' '+height;
    const base=node('drawing',[header,...items.map(op=>op.join(' '))].join('|'));
    if(graphic){
      check(plain(graphic)&&!graphic.includes('|'),'Expected graphic path');
      check(Array.isArray(crop)&&crop.length===4&&crop.every(n=>Number.isInteger(n)&&n>=0&&n<=8192),'Invalid graphic crop');
      check(Array.isArray(plotInset)&&plotInset.length===4&&plotInset.every(Number.isInteger)&&
        plotInset[0]>=0&&plotInset[1]>=0&&plotInset[2]>plotInset[0]&&plotInset[3]>plotInset[1]&&
        plotInset[2]<=width&&plotInset[3]<=height,'Invalid plot inset');
      base.graphic=graphic;base.crop=crop;base.plotInset=plotInset;
    }
    return base;
  },
  image:(path,text,{width=100,crop=null,top=false,rotate=0}={})=>
    ({...node('image',text),path,width,crop,top,rotate}),
  panel:(path,text,options)=>({...node('image',text),path,width:options.width??100,crop:options.crop,top:options.top,rotate:options.rotate??0,panel:options}),
  code: text => node('code',text),
  aligned:(left,right,{id,number,reference})=>({
    ...node('aligned',right),left,number,id,reference
  }),
  equation: tex => node('equation',tex),
});
function options(spec) {
  for (const [key,value] of Object.entries(spec)) {
    const ok = key==='label' ? plain(value) :
      key==='counter' ? value===false || (typeof value==='string' && namePattern.test(value)) :
      key==='scope' ? ['section','document'].includes(value) :
      key==='style' ? ['text','emphasis'].includes(value) :
      key==='silent' ? value === true : false;
    check(ok,'Invalid environment option '+key+'='+String(value));
  }
  return spec;
}
const sources = new Map(), imported = new Set(), defaults = new Map(), loaded = new Map();
const builtinSource = name => 'typiset:/packages/'+name+'.mjs';
// Registration makes a name available to @import. It adds no commands yet.
export function definePackage(name, source) {
  check(namePattern.test(name) && !sources.has(name) && !packages.has(name),
    'Invalid or duplicate module '+name);
  check(typeof source==='string' && source,'Expected a module source');
  sources.set(name,source);
}
function readPackage(name, source) {
  if(loaded.has(name))return loaded.get(name);
  const ns=loadPackage(source);
  registerStyles(ns.styles);
  if (ns.locales !== undefined) {
    registerLocales(ns);
    if (ns.default === undefined) {
      loaded.set(name,null);
      return null;
    }
  }
  const definitions=ns.default;
  check(definitions && Object.getPrototypeOf(definitions)===Object.prototype,
    'Expected an object of commands as the default export');
  loaded.set(name,definitions);
  return definitions;
}
function load(name, alias) {
  if(defaults.has(name)){
    check(!imported.has(name),'Duplicate import '+name);
    if(alias){
      check(!packages.has(alias),'Namespace already used: '+alias);
      register(alias,defaults.get(name),false);
    }
    imported.add(name);return;
  }
  check(sources.has(name),'Unknown module '+name);
  check(!imported.has(name),'Duplicate import '+name);
  const ns=alias||name;
  check(!packages.has(ns),'Namespace already used: '+ns);
  const definitions=readPackage(name,sources.get(name));
  if (definitions === null) packages.add(ns);
  else register(ns,definitions,!alias,!builtins.includes(name));
  imported.add(name);
}
function register(pkg, definitions, expose=true, opaque=false) {
  check(namePattern.test(pkg) && !packages.has(pkg),'Invalid or duplicate package '+pkg);
  const entries = Object.entries(definitions);
  check(entries.length,'Empty package '+pkg);
  for(const [name,spec] of entries) {
    check(namePattern.test(name) && !reserved.has(name),'Invalid or reserved command '+name);
    const {parse,document=false,...config}=spec;
    check(typeof document==='boolean','Invalid document flag');
    check(typeof parse==='function','Missing parser for '+pkg+'.'+name);
    const id=pkg+'.'+name;
    commands.set(id,{id,parse,document,opaque,config:options(config)});
    if(expose)aliases.set(name,aliases.has(name)?null:id);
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
  const cmd=lookup(name);
  Object.assign(cmd.config,options(config));
  if(Object.hasOwn(config,'label'))cmd.explicitLabel=true;
}
const bibliography=new Map();
export function addBibliography(text) {
  for(const item of readBib(text)){
    check(!bibliography.has(item.key),'Duplicate bibliography key '+item.key);
    bibliography.set(item.key,item);
  }
}
export function expandDocument(markdown,css) {
  check(typeof markdown==='string','Build script must yield a Markdown string');
  check(markdown.length <= 16 * 1024 * 1024, 'source exceeds size limit');
  check(!/[\x00-\x08\x0b\x0c\x0e-\x1f]/.test(markdown),'Reserved input character');
  const lines=markdown.split(/\r\n?|\n/, 200001), parts=[], labels=new Map(), titles=new Map(), counts=new Map();
  check(lines.length <= 200000, "too many input lines");
  let figureNumber=0, equationNumber=0, section=0, started=false, display='', openedAt=0;
  const settings = new Set(), tables = new Map();
  const tableGroups = new Map();
  function readTable(id) {
    check(tables.has(id),'Expected a preceding table #'+id);
    return tables.get(id);
  }
  let first=0, citationStyle='numeric';
  const citeOptions=readCiteOptions('');
  const names=new Map(), aliases=new Map(), bibSets=new Map();
  let localeOverride='', bibStyle;
  while(first<lines.length){
    const {text:line}=readHeader(lines[first],first+1);
    if(!line.trim()){first++;continue;}
    if(!/^@import\b/.test(line))break;
    const m=/^@import\s+([a-z][\w-]*)(?:\s+as\s+([a-z][\w-]*))?\s*$/.exec(line);
    check(m,'line '+(first+1)+': expected @import package [as alias]');
    try{load(m[1],m[2]);}catch(e){throw Error('line '+(first+1)+': '+e.message);}
    first++;
  }
  const initial=readHeader(lines[first] || '',first+1).text;
  const articleMatch=/^@article(?:\s+(\S+))?$/.exec(initial);
  const articleTag=articleMatch?.[1]||'';
  let locale=articleTag ? findLocale(articleTag) : 'en';
  check(locale,'line '+(first+1)+': expected @article [locale], unknown locale '+articleTag);
  const chinese=locale==='zh-CN';
  const article=!!articleMatch;
  let displayStart=0;
  function finishDisplay(){
    const firstLine=parts[displayStart];
    const text=parts.length===displayStart+1?firstLine.text:
      parts.slice(displayStart).map(p=>p.text).join('\n');
    const id=readEquationLabel(text);
    if(id){
      firstLine.equationNumber=++equationNumber;
      if(id.length<=96)firstLine.equationId=id;
    }
  }
  let styleLine=first+1;
  while(styleLine<lines.length && !lines[styleLine].trim()) styleLine++;
  for(let i=first;i<lines.length;i++){
    const at=i+1;
    let line=lines[i];
    if(display){
      if(line.includes("%"))line=math.stripComment(line).trimEnd();
      parts.push({text:line,at});
      if(line.trimEnd().endsWith(display)){display='';finishDisplay();}
      continue;
    }
    const header=readHeader(line,at);
    line=header.text;
    line=line.replaceAll('<<','«').replaceAll('>>','»');
    if(header.name==='article'){
      if(i!==first) throw Error('line '+at+': misplaced @article');
      // The stylesheet carries the layout language for script-only locales.
      line=articleTag ? '@article '+layoutLanguage(locale) : '@article';
    }
    if(header.name==='ref'){
      try{line=readRef(header.args).text;}
      catch(e){throw Error('line '+at+': '+e.message);}
    }
    if(line.startsWith('$$')||line.startsWith('\\[')){
      if(line.includes("%"))line=math.stripComment(line).trimEnd();
      displayStart=parts.length;
      const end=line.startsWith('$$')?'$$':'\\]';
      if(!line.slice(2).trimEnd().endsWith(end)){display=end;openedAt=at;}
      parts.push({text:line,at});
      if(!display)finishDisplay();
      continue;
    }
    if(header.name==='cite-style'){
      check(i===styleLine&&article,'line '+at+': place @cite-style immediately after @article');
      try{citationStyle=readCiteStyle(header.args);}
      catch(e){throw Error('line '+at+': '+e.message);}
      if(/compact|compress/.test(header.args))citeOptions.compress=true;
      if(citationStyle==='author-year')parts.push({at,text:'@cite-style author-year'});
      continue;
    }
    if(['locale','bibstyle','cite-options','crefname','crefabbr','cite-alias','bibset',
        'printbibliography','bookmark','backref','textfield','checkbox','choice','button',
        'pagenumbering','page-style','pagestyle'].includes(header.name)){
      check(article || header.name==='locale','line '+at+': @'+header.name+' requires @article');
      try{
        if(header.name==='locale'){
          localeOverride=findLocale(header.args);
          check(localeOverride,
                'Unknown locale '+header.args.trim());
          locale=localeOverride;
          css += '\ndocument { typiset-locale: ' + locale + '; }\n';
        }else if(header.name==='bibstyle'){
          const style=bibStyles[header.args.trim()];
          check(style!==undefined,'Unknown bibliography style '+header.args.trim());
          bibStyle=style;
        }else if(header.name==='cite-options'){
          Object.assign(citeOptions,readCiteOptions(header.args));
        }else if(header.name==='crefname'||header.name==='crefabbr'){
          const m=/^(\S+)\s+(.+?)(?:\s+\/\s+(.+))?$/.exec(header.args.trim());
          check(m,'Expected name singular [ / plural]');
          const current=names.get(m[1])||{};
          if(header.name==='crefname')current.name=m[2];
          else current.abbr=m[2];
          names.set(m[1],current);
          names.set(m[1].toLowerCase(),current);
        }else if(header.name==='cite-alias'){
          const m=/^([\w:.-]+)\s+(.+)$/.exec(header.args.trim());
          check(m,'Expected citation key and alias');
          aliases.set(m[1],m[2].trim());
        }else if(header.name==='bibset'){
          const m=/^([A-Za-z][\w-]{0,31})\s+(.+)$/.exec(header.args.trim());
          check(m,'Expected bibliography set name and keys');
          bibSets.set(m[1],m[2].trim().split(/[\s,]+/).filter(Boolean));
        }else if(header.name==='bookmark'){
          const m=/^([1-6])\s+(.+?)(?:\s+\{#([\w:.-]{1,80})\})?$/.exec(header.args.trim());
          check(m,'Expected bookmark level and title');
          const id=m[3]||('bm'+m[1]+'-'+m[2].toLowerCase().replace(/[^a-z0-9]+/g,'-').replace(/^-|-$/g,''));
          check(id,'Invalid bookmark id');
          parts.push({at,text:m[2],bookmark:'bm'+m[1]+':'+id,bookmarkPublicId:m[3]||''});
        }else if(header.name==='printbibliography'){
          const args=header.args.trim().split(/\s+/);
          const set=args[0] || '';
          const sortMode=args[1] === 'author' || set === 'authororder' ? 'author' : '';
          let keys=set ? bibSets.get(set) : [...bibliography.keys()];
          check(keys,'Unknown bibliography set '+set);
          if (sortMode) keys = sortBibKeys(keys, bibliography, 'author');
          const title=set ? set[0].toUpperCase()+set.slice(1) : (chinese?'参考文献':'References');
          parts.push({at,text:'## '+title+' {#bib-'+ (set||'main') +'}'});
          for(const key of keys){
            const record=bibliography.get(key);
            check(record,'missing BibTeX record '+key);
            const entry=formatBib(record,chinese,0,bibStyle||0,locale);
            check(bibPlain(entry),'Invalid bibliography text for '+record.key);
            parts.push({at,text:entry,bibPrint:key,bibPrintSet:set||'main'});
          }
        }else if(header.name==='backref'){
          citeOptions.backref=header.args.trim()!=='false';
        }else if(header.name==='textfield'){
          const m=/^([A-Za-z][\w-]{0,31})(?:\s+(.+))?$/.exec(header.args.trim());
          check(m,'Expected text field name');
          parts.push({at,text:(m[2]||m[1]),bookmark:'tf:'+m[1]});
        }else if(header.name==='checkbox'){
          const m=/^([A-Za-z][\w-]{0,31})(?:\s+(.+))?$/.exec(header.args.trim());
          check(m,'Expected checkbox name');
          parts.push({at,text:(m[2]||m[1]),bookmark:'cb:'+m[1]});
        }else if(header.name==='choice'){
          const m=/^([A-Za-z][\w-]{0,31})\s+(.+)$/.exec(header.args.trim());
          check(m,'Expected choice name and options');
          const options=m[2].split(/\s*\/\s*/).map(item=>item.trim()).filter(Boolean);
          check(options.length>=2&&options.length<=8,'Expected two to eight choice options');
          parts.push({at,text:options.join(' / '),bookmark:'ch:'+m[1]});
        }else if(header.name==='button'){
          const m=/^([A-Za-z][\w-]{0,31})(?:\s+(.+))?$/.exec(header.args.trim());
          check(m,'Expected button name');
          parts.push({at,text:(m[2]||m[1]),bookmark:'bt:'+m[1]});
        }else if(header.name==='pagenumbering'||header.name==='page-style'||header.name==='pagestyle'){
          const style=header.args.trim().toLowerCase();
          check(['roman','decimal','arabic','alpha'].includes(style),'Expected decimal, roman or alpha page labels');
          const stored=style==='arabic'?'decimal':style;
          parts.push({at,text:stored,bookmark:'pl:'+stored});
        }
      }catch(e){throw Error('line '+at+': '+e.message);}
      continue;
    }
    if(line.startsWith('![')){
      const suffix=/\{#([-\w:.]{1,96})\}$/.exec(line.trimEnd());
      const text=suffix&&/[ \t]/.test(line[suffix.index-1])?line.slice(0,suffix.index).trimEnd():line.trimEnd();
      if(text.endsWith(')')&&text.includes('](')){
        parts.push({text,at,figureNumber:++figureNumber,imageId:suffix?.[1]});
        continue;
      }
    }
    if(/^## /.test(line))section++;
    const {file,fence,name,args}=header;
    check(name!=='import','line '+at+': imports must precede content');
    check(!file||i===first,'line '+at+': @document must follow imports');
    if(file||fence)check(!reserved.has(name),'line '+at+': expected a DSL command');
    if(!name || (reserved.has(name) && name!=='set')){
      parts.push({text:line,at});continue;
    }
    try{
      if(name==='set'){
        check(!started,'@set must precede package commands');
        const {target,pairs}=readOptions(lines[i],at,header.offset);
        for(const [option,value] of pairs){
          const key=lookup(target).id+'.'+option;
          check(!settings.has(key),'Duplicate option '+key);
          settings.add(key);
          configure(target,{[option]:value});
        }
        continue;
      }
      started=true;
      const cmd=lookup(name);
      const config={scope:'document',style:'text',...cmd.config};
      if(!cmd.explicitLabel&&config.label)config.label=label(locale,config.label);
      Object.freeze(config);
      let title=args.trim(),anchor='';
      if(title.startsWith('#')){
        const m=/^#([\w:.-]{1,96})(?:\s+(.*))?$/.exec(title);
        check(m,'Invalid anchor '+title);
        anchor=m[1];title=m[2]||'';
        check(!labels.has(anchor),'Duplicate anchor '+anchor);
      }
      // An optional class styles the environment without changing its anchor.
      const styleClass=/^\{\.([a-zA-Z_][\w-]*)\}(?:\s+|$)/.exec(title);
      if(styleClass)title=title.slice(styleClass[0].length);
      const body=[];
      let form='line';
      if(file){
        check(cmd.document,'Command does not accept a whole document');
        form='document';
        while(++i<lines.length)body.push(lines[i]);
      }else if(fence){
        form='fence';
        while(++i<lines.length && lines[i].trimEnd()!==header.indent+':::')body.push(lines[i]);
        check(i<lines.length,'line '+at+': Unclosed ::: block');
      }else if(lines[i+1]?.startsWith(header.indent) && lines[i+1].trim() &&
               /^(?:  |\t)/.test(lines[i+1].slice(header.indent.length))){
        form='indent';
        while(i+1<lines.length){
          const raw=lines[i+1];
          if(raw.trim() && !raw.startsWith(header.indent))break;
          const next=raw.slice(header.indent.length);
          if(next.startsWith('  ')){body.push(next.slice(2));i++;}
          else if(next.startsWith('\t')){body.push(next.slice(1));i++;}
          else if(!next.trim()){body.push('');i++;}
          else break;
        }
        while(body.length&&!body[body.length-1].trim())body.pop();
      }
      let number='';
      if(config.counter){
        const prefix=config.scope==='section'&&section?section+'.':'';
        const key=cmd.id.split('.')[0]+'/'+config.counter+'/'+config.scope+'/'+prefix;
        counts.set(key,(counts.get(key)||0)+1);
        number=prefix+counts.get(key);
        if(config.counter==='figure'&&config.scope==='document')number=String(++figureNumber);
      }
      const reference=[config.label,number].filter(Boolean).join(' ')||title;
      if(anchor){
        check(reference,'Anchor requires a label or title');
        labels.set(anchor,reference);
        if(title?.trim())titles.set(anchor,title.trim());
      }
      const input={equationStart:equationNumber+1,locale,readTable,readTableGroups:id=>tableGroups.get(id),form,title,body:body.join('\n'),anchor,number,reference,config,line:at};
      let nodes=cmd.parse(Object.freeze(input),emit);
      check(Array.isArray(nodes)&&nodes.length<=100000,'Parser must return a node array');
      if(cmd.config.silent){
        check(!nodes.length,'Silent command must not emit nodes');
        continue;
      }
      check(nodes.length>0,'Parser must return a non-empty node array');
      if(anchor&&nodes.some(item=>item?.type==='thead')){
        const rows=nodes.filter(item=>['thead','tr'].includes(item?.type))
          .map(item=>item.text.slice(1,-1).split('|').map(v=>v.trim()));
        // A spanning header decorates the column names, not the table data.
        if(nodes.some(item=>item?.type==='thead'&&item.grid==='labels')){
          let current='';
          const groups=rows.shift().map(name=>name==='>'?current:(current=name));
          tableGroups.set(anchor,Object.freeze(groups));
        }
        tables.set(anchor,expandSpans(rows));
      }
      // Only a group of left-aligned rows may begin without a left operand.
      const alignedRows=nodes.filter(item=>item?.type==='aligned');
      const leftAligned=alignedRows.length>1 && alignedRows.every(row=>row.left==='');
      let firstAligned=true, numberedDisplay=false;
      for(const [index,item] of nodes.entries()){
        const textOk=item.type==='code'?plainCode(item.text):plain(item.text);
        check(item && textOk && ['heading','text','emphasis','step','equation','drawing','thead','tr','code','image','aligned'].includes(item.type) &&
          Number.isInteger(item.indent) && item.indent>=0 && item.indent<=8,'Invalid node '+index);
        if(item.type==='equation'&&hasEquationLabel(item.text))equationNumber++;
        let text=item.type==='equation'?'$$'+item.text+'$$':item.text;
        if(chinese&&(item.type==='heading'||item.type==='image')&&text.startsWith(reference+'. '))
          text=reference+'  '+text.slice(reference.length+2);
        const fields=['\x1e'+item.type,cmd.id,index?'':anchor,item.indent];
        if(item.id){
          check(/^[\w:.-]{1,96}$/.test(item.id)&&!labels.has(item.id)&&plain(item.reference),'Invalid or duplicate anchor '+item.id);
          labels.set(item.id,item.reference);
          fields[2]=item.id;
        }
        if(item.type==='aligned'){
          check((plain(item.left)||((!firstAligned||leftAligned)&&item.left===''))&&Number.isInteger(item.number)&&item.number>=0&&(!item.id||item.number>0)&&item.number<=100000,'Invalid equation');
          // A tag on any row belongs to the entire contiguous display.
          if(nodes[index-1]?.type!=='aligned'){
            numberedDisplay=false;
            for(let j=index;nodes[j]?.type==='aligned';++j){
              if(nodes[j].number>0){numberedDisplay=true;break;}
            }
          }
          fields[3]=firstAligned?1:0;
          firstAligned=false;
          equationNumber=Math.max(equationNumber,item.number);
          fields.push(item.number,item.left);
        }
        if(item.type==='thead'||item.type==='tr'){
          check(!item.grid || item.grid==='rule' ||
            (item.type==='tr' && ['span','span-rule'].includes(item.grid)) || (item.type==='thead'&&item.grid==='labels') ||
            item.grid.split(',').every(track=>/^(?:auto|\*|[1-9]\d{0,3}\*?)$/.test(track)),'Invalid grid');
          let grid=item.grid||'';
          if(item.continued!==undefined){
            check(item.type==='thead' && grid!=='labels' && plain(item.continued) &&
              !/[\[\]|$\\]/.test(item.continued),'Expected a plain continuation caption');
            grid+=';'+item.continued;
          }
          fields.push(grid);
        }
        if(item.type==='drawing'&&item.graphic){
          fields.push(item.graphic,item.crop.join(','),item.plotInset.join(','));
        }
        if(item.type==='image'){
          check(plain(item.path),'Expected image path');
          const p=item.panel;
          if(p){
            check(/^[\w:.-]{1,96}$/.test(p.id)&&!labels.has(p.id),'Invalid or duplicate anchor '+p.id);
            labels.set(p.id,p.reference);
            fields[2]=p.id;
          }
          const rotation=item.rotate??0;
          check(Number.isInteger(rotation)&&Math.abs(rotation)<=270&&rotation%90===0,'Invalid image rotation');
          fields.push(item.path,[item.width,item.top?1:0,p?p.index+1:0,p?p.count:0,...(item.crop||[0,0,0,0]),rotation].join(' '));
        }
        check(parts.length<200000,'too many expanded lines');
        const sourceLine = item.type === 'code' && Number.isInteger(item.bodyLine) &&
          item.bodyLine > 0 && item.bodyLine <= body.length ? at + item.bodyLine : at;
        parts.push({at:sourceLine,text,leftAligned:item.type==='aligned' && leftAligned,numberedDisplay:item.type==='aligned' && numberedDisplay,sub:item.panel?.id||item.id,columns:item.panel?.columns,group:input,styleClass:styleClass?.[1],opaque:cmd.opaque,tag:cmd.id.split('.')[1],kind:item.type,highlight:item.type==='code'&&item.highlight===true,prefix:[...fields,''].join('\t')});
      }
    }catch(error){throw new Error('line '+at+' @'+name+': '+error.message);}
  }
  check(!display,'line '+openedAt+': unclosed display formula');
  if(bibliography.size){
    check(article,'--bib requires @article');
    for(const record of bibliography.values()) {
      const entry=formatBib(record,chinese,0,bibStyle||0,locale);
      check(bibPlain(entry),'Invalid bibliography text for '+record.key);
      parts.push({text:'@ref '+record.key+' '+entry,at:lines.length+1});
    }
  }
  if(citeOptions.compress)css += '\np, li, td, th { typiset-citation-ranges: compact; }\n';
  if(locale && locale!=='en') css += '\ndocument { typiset-locale: ' + locale + '; }\n';
  return tree(parts,labels,css,citationStyle,bibliography,chinese,
              {locale, names, titles, aliases, citeOptions, bibStyle});
}
export function registerStyles(styles) {
  if (styles === undefined) return;
  check(styles && Object.getPrototypeOf(styles)===Object.prototype,
    'Expected a styles object');
  for (const [name, fn] of Object.entries(styles)) style(name, fn);
}
function preload(name, definitions) {
  check(!sources.has(name),'Module already registered: '+name);
  register(name,definitions);
  defaults.set(name,definitions);
}
for(const name of preloaded)preload(name,readPackage(name,builtinSource(name)));
for(const name of builtins)definePackage(name,builtinSource(name));

// Build scripts run in the global scope and cannot import, so this stays global.
globalThis.typiset=Object.freeze({math,style,grammar,configure,package:preload});
