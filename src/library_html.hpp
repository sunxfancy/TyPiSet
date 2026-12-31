#pragma once
#include "reading_media.hpp"
#include "doi.hpp"
#include <typiset/publication.hpp>
#include <sstream>

namespace typiset {
// Embed escaped content as inert markup. Never interpolate manuscript text into scripts.
inline std::string library_html(PublicationReader& reader) {
    std::ostringstream out;
    out << R"LIB(<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TyPiSet · 我的书库</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#f9f8f3;color:#213c36;font:15px/1.6 system-ui}
header{background:#163e37;color:#fff;padding:1rem 4vw;display:flex;align-items:center;gap:1rem;flex-wrap:wrap}
header b{font: bold 25px Georgia;margin-right:auto}header input{width:min(100%,27rem)}
button,select,input,textarea{font:inherit;color:inherit;background:white;border:1px solid #cedad2;border-radius:7px;padding:.44rem .8rem}
header input,header button{color:#17483a}button{cursor:pointer}button:hover,button[aria-pressed=true]{background:#d9eadc}
main{display:grid;grid-template-columns:16rem minmax(0,1fr);gap:5vw;margin:2rem 4vw}
nav{position:sticky;top:1rem;align-self:start;max-height:95vh;overflow:auto}
nav>*{width:100%;margin-bottom:.6rem;text-align:left;overflow-wrap:anywhere}
a{color:#13685a}section:target{background:#e1eee5}nav label{display:block;font-weight:600}#books button{display:block;text-align:left;width:100%;background:transparent;border:0}
#books button.active{background:#e2ede5;font-weight:600}article{max-width:46em;margin:auto;width:100%;padding-bottom:50vh}
section{padding:.75em .8em;border-left:3px solid transparent;overflow-wrap:anywhere}
section.picked{border-color:#ba692e;background:#fff6e8}section.current{border-color:#236c57}
summary,small,output{font:14px/1.6 system-ui;color:#4c7366}summary{cursor:pointer}
p,h2{white-space:pre-wrap;font:1.1em/1.85 Georgia,serif;margin:.35em 0}h2{font-size:1.6em;font-weight:bold}
svg,canvas{max-width:100%;vertical-align:middle}canvas{height:auto}textarea{width:100%;margin-top:8px}
.table{display:flex;background:#edf2ef}.table span{flex:1;min-width:0;padding:.25em;border:1px solid #ccd9ce}#status{color:#ffd7aa}
@media(max-width:720px){main{display:block;margin:1rem}nav{position:static;max-height:none}#books{max-height:9rem;overflow:auto}}
@media print{header,nav,details,output{display:none}main{display:block}}
</style>
<header><b>TyPiSet</b><span id="status"></span><input id="query" type="search" placeholder="在当前书架中搜索" aria-label="搜索">
<button id="size" title="切换字号">Aa</button></header>
<main><nav><label for="shelf">我的书架</label><select id="shelf">
<option value="all">全部藏书</option><option value="star">收藏</option><option value="notes">批注</option>
<option value="picks">已选段落</option>)LIB";
    unsigned number = 0;
    for (const auto& shelf : reader.shelves()) {
        out << "<option value=\"" << number << "\" data-books=\"";
        for (auto book : shelf.documents) {
            out << book << ' ';
        }
        out << "\" data-children=\"";
        for (auto child : shelf.children) {
            out << child << ' ';
        }
        out << "\">书架 " << number++ << "</option>";
    }
    out << R"LIB(</select><div id="books"></div><button id="favorite">收藏本书</button>
<button id="create">新建书架</button><button id="add">将本书加入书架</button>
<button id="remove">移出当前书架</button><button id="drop">删除自建书架</button>
<button id="download">下载选段计划</button><button id="backup">导出批注</button>
<output id="count"></output></nav><article>)LIB";
    number = 0;
    for (const auto& entry : reader.entries()) {
        auto snapshot = reader.load(entry);
        out << "<div data-index=\"" << number++ << "\" data-book=\"";
        html_text(out, entry.document);
        out << "\" data-rev=\"";
        html_text(out, entry.revision);
        out << "\">";
        size_t i = 0;
        for (const auto& block : snapshot.view().document().blocks) {
            out << "<section ";
            if (!block.component.anchor.empty()) {
                out << "id=\"anchor-" << number << '-';
                html_text(out, block.component.anchor);
                out << "\" ";
            }
            out << "data-node=\"";
            html_text(out, snapshot.key(i++));
            out << "\"><small>";
            html_text(out, entry.document + " · " + entry.revision);
            out << "</small>";
            if (!block.image.rgb.empty()) {
                reading_image(out, block.image);
            }
            const bool table = block.role == Role::table_head || block.role == Role::table_row;
            if (block.level) {
                out << "<h2>";
            } else if (table) {
                out << "<p class=table>";
            } else {
                out << "<p>";
            }
            size_t formula = 0, link = 0;
            auto content = [&](std::string_view part) {
                size_t pos = part.data() - block.text.data();
                while (link < block.links.size() &&
                       size_t(block.links[link].start) < pos + part.size()) {
                    const auto& span = block.links[link++];
                    if (size_t(span.start) < pos || size_t(span.end) > pos + part.size()) {
                        throw Error(ErrorCode::argument, "invalid cell link");
                    }
                    html_inline(out, part.substr(0, span.start - pos), block, formula);
                    out << "<a rel=\"noreferrer\" href=\"";
                    if (!reference_url(span.target)) {
                        out << "#anchor-" << number << '-';
                    }
                    html_text(out, span.target);
                    out << "\">";
                    html_inline(
                        out, part.substr(span.start - pos, span.end - span.start), block, formula);
                    out << "</a>";
                    part.remove_prefix(span.end - pos);
                    pos = span.end;
                }
                html_inline(out, part, block, formula);
            };
            std::string_view text = block.text;
            if (table) {
                text.remove_prefix(1);
                while (!text.empty()) {
                    auto split = text.find('|');
                    out << "<span>";
                    content(text.substr(0, split));
                    out << "</span>";
                    if (split == text.npos) {
                        break;
                    }
                    text.remove_prefix(split + 1);
                }
            } else {
                content(text);
            }
            out << (block.level ? "</h2>" : "</p>") << "</section>";
            if (out.tellp() > 128 * 1024 * 1024) {
                throw Error(ErrorCode::limit,
                            "HTML library exceeds 128 MiB; export a smaller selection");
            }
        }
        out << "</div>";
    }
    out << R"LIB(</article></main><script>
'use strict';
)LIB" << media_script
        << R"LIB(
const el=id=>document.getElementById(id), shelf=el('shelf'), query=el('query');
const books=[...document.querySelectorAll('[data-book]')], blocks=[...document.querySelectorAll('section')];
const name=b=>JSON.stringify([b.dataset.book,b.dataset.rev]);
const ref=s=>[s.parentElement.dataset.book,s.parentElement.dataset.rev,s.dataset.node];
const key=s=>JSON.stringify(ref(s)), storage='typiset.library.v1/'+location.pathname;
let state={custom:[],stars:[],notes:{},picks:[],size:0}, current=null;
try { Object.assign(state,JSON.parse(localStorage.getItem(storage))); }
catch {el('status').textContent='无法读取本地记录'}
function save(){
    try{localStorage.setItem(storage,JSON.stringify(state))}
    catch{el('status').textContent='无法保存，请导出批注'}
}
const byKey=new Map(blocks.map(s=>[key(s),s]));
const byName=new Map(books.map(b=>[name(b),b]));
const button=(label,fn)=>{const b=document.createElement('button');b.textContent=label;b.onclick=fn;return b};
document.querySelector('article').addEventListener('click',event=>{
    const link=event.target.closest('a[href^="#anchor-"]');
    if(!link)return;
    const target=el(link.hash.slice(1));
    if(!target)return;
    query.value='';shelf.value='all';render(target.parentElement);
    state.position=key(target);save();
});
function numbers(str){return str.trim()?str.trim().split(' '):[]}
function scope(){
    const allowed=new Set(), todo=[shelf.value], seen=new Set();
    while(todo.length){
        const id=todo.pop();
        if(seen.has(id))continue;
        seen.add(id);
        const d=shelf.options[4+Number(id)].dataset;
        numbers(d.books).forEach(i=>allowed.add(i));
        todo.push(...numbers(d.children));
    }
    return allowed;
}
function updateShelves(){
    for (const o of [...shelf.querySelectorAll('[data-custom]')])o.remove();
    state.custom.forEach((group,i)=>{
        const option=new Option(group.title,'custom'+i);
        option.dataset.custom=i;shelf.add(option);
    });
}
function custom(){return state.custom[shelf.selectedOptions[0]?.dataset.custom]}
updateShelves();
el('create').onclick=()=>{
    const title=prompt('新书架名称')?.trim();
    if(!title)return;
    state.custom.push({title,books:current?[name(current)]:[]});
    updateShelves();shelf.value='custom'+(state.custom.length-1);render(current);save();
};
el('add').onclick=()=>{
    const choices=state.custom.map((g,i)=>(i+1)+' · '+g.title);
    const id=Number(prompt('选择书架编号\n'+choices.join('\n')))-1;
    const g=state.custom[id];
    if(!g||!current)return;
    if(!g.books.includes(name(current)))g.books.push(name(current));
    shelf.value='custom'+id;render(current);save();
};
el('remove').onclick=()=>{
    const g=custom();g.books=g.books.filter(id=>id!==name(current));render();save();
};
el('drop').onclick=()=>{
    if(!confirm('删除书架？原书和批注将保留。'))return;
    state.custom.splice(+shelf.selectedOptions[0].dataset.custom,1);
    updateShelves();shelf.value='all';render(current);save();
};
function render(preferred){
    const filter=shelf.value, ids=/^\d+$/.test(filter)?scope():null;
    const term=query.value.trim().toLowerCase();
    const visible=books.filter(b=>custom()?custom().books.includes(name(b)):ids?ids.has(b.dataset.index):filter!=='star'||state.stars.includes(name(b)));
    current=visible.includes(preferred)?preferred:visible[0];
    const multi=term||filter==='notes'||filter==='picks';
    el('books').replaceChildren();
    for(const book of visible){
        const b=button(book.dataset.book+' · '+book.dataset.rev,()=>{
            query.value='';
            if(['notes','picks'].includes(shelf.value))shelf.value='all';
            render(book);window.scrollTo(0,0);save();
        });
        if(!multi&&book===current)b.className='active';
        el('books').append(b);
    }
    const allowed=new Set(visible);
    for(const b of books)b.hidden=!allowed.has(b)||(!multi&&b!==current);
    let n=0;
    for(const s of blocks){
        const id=key(s), picked=state.picks.includes(id);
        s.classList.toggle('picked',picked);
        s.hidden=s.parentElement.hidden||(filter==='notes'&&!state.notes[id])||
            (filter==='picks'&&!picked)||(term&&!s.querySelector('p,h2').textContent.toLowerCase().includes(term));
        if(!s.hidden)n++;
    }
    el('count').textContent=n+' 段 · 已选 '+state.picks.length+' 段';
    el('remove').hidden=el('drop').hidden=!custom();
    el('remove').disabled=!current||!!multi;
    el('add').disabled=!state.custom.length||!current||!!multi;
    el('favorite').disabled=!current||!!multi;
    el('favorite').textContent=current&&state.stars.includes(name(current))?'取消收藏':'收藏本书';
    el('download').disabled=!state.picks.length;
    state.book=current?name(current):null;
    state.shelf=filter;state.term=query.value;
}
for(const s of blocks){
    const id=key(s), d=document.createElement('details'), summary=document.createElement('summary');
    summary.textContent=(state.notes[id]?'已有批注 · ':'')+s.dataset.node+' · 批注与选段';
    d.append(summary);s.append(d);
    d.ontoggle=()=>{
        if(!d.open||d.children.length>1)return;
        const note=document.createElement('textarea');
        note.placeholder='输入批注，自动保存在本机';note.value=state.notes[id]||'';
        note.oninput=()=>{
            if(note.value)state.notes[id]=note.value;else delete state.notes[id];
            summary.textContent=(note.value?'已有批注 · ':'')+s.dataset.node+' · 批注与选段';
            save();
        };
        const pick=button('',()=>{
            state.picks=state.picks.includes(id)?state.picks.filter(k=>k!==id):[...state.picks,id];
            update();render(current);save();
        });
        function update(){pick.textContent=state.picks.includes(id)?'移除选段':'加入选段'}
        update();
        d.append(note,pick,button('回到原文',()=>{
            query.value='';shelf.value='all';render(s.parentElement);s.scrollIntoView();save();
        }));
    };
}
function download(filename,data){
    const a=document.createElement('a');
    a.href=URL.createObjectURL(new Blob([data],{type:'text/plain;charset=utf-8'}));
    a.download=filename;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000);
}
el('backup').onclick=()=>download('notes.json',JSON.stringify(state.notes,null,2));
el('download').onclick=()=>{
    let plan='TYPLAN1\n';
    state.picks.filter(id=>byKey.has(id)).forEach((id,i)=>{
        const fields=ref(byKey.get(id)).map(v=>'"'+v.replace(/["\\]/g,'\\$&')+'"').join(' ');
        plan+='item p'+i+' '+fields+' 0 1 "" ""\n';
        if(i)plan+='after p'+(i-1)+'\n';
    });
    download('selection.typlan',plan);
};
el('favorite').onclick=()=>{
    const id=name(current);
    state.stars=state.stars.includes(id)?state.stars.filter(k=>k!==id):[...state.stars,id];
    render(current);save();
};
function resize(){document.querySelector('article').style.fontSize=[17,20,23][state.size]+'px'}
el('size').onclick=()=>{state.size=(state.size+1)%3;resize();save()};
shelf.onchange=()=>{render();save()};
query.oninput=()=>{render(current);save()};
if([...shelf.options].some(o=>o.value===state.shelf))shelf.value=state.shelf;
query.value=state.term||'';state.picks=state.picks.filter(id=>byKey.has(id));
resize();render(byName.get(state.book));
const last=byKey.get(state.position);
if(last&&!last.hidden)last.scrollIntoView();
let timer;
window.addEventListener('scroll',()=>{
    clearTimeout(timer);timer=setTimeout(()=>{
        const s=blocks.find(b=>!b.hidden&&b.getBoundingClientRect().bottom>0);
        if(s){state.position=key(s);save()}
    },120)
});
</script></html>)LIB";
    return out.str();
}
} // namespace typiset
