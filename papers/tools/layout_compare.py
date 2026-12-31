"""Build a standalone overlay viewer for matching PDF filenames in two folders."""
import argparse
import base64
import json
from pathlib import Path

import pymupdf

HTML = """<!doctype html><html lang="zh"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>TyPiSet · 版面对照</title>
<style>
body{font:15px system-ui;margin:0;background:#e7ebed;color:#172c36}
header{position:sticky;top:0;background:#fff;padding:12px 3vw;z-index:1;
box-shadow:0 1px 4px #1232;display:flex;flex-wrap:wrap;align-items:center;gap:10px}
select,button,input{font:inherit;padding:5px;border:1px solid #aab9c0;border-radius:5px}
button{cursor:pointer;background:#f5f8fa}input{width:4em}b{color:#00645c}
main{display:flex;gap:2vw;padding:1vw 3vw;align-items:flex-start}
figure{margin:0;width:46vw}img,canvas{width:100%;display:block;background:white}
figcaption{margin:0 0 8px}#diff{width:min(94vw,940px);margin:auto}
[hidden]{display:none}main.zoom figure{min-width:950px}
</style>
<header><b>TyPiSet　版面对照</b><select id="paper" aria-label="论文"></select>
<button id="prev">←</button><label>原稿 <input id="a" type="number" min="1" value="1"></label>
<label>排版稿 <input id="b" type="number" min="1" value="1"></label><button id="next">→</button>
<select id="mode" aria-label="模式"><option>双色叠图</option><option>并排查看</option></select>
<button id="size">放大 / 复原</button></header>
<main><figure id="diff"><figcaption><span style="color:#c03942">红色为原稿</span>　
<span style="color:#007799">蓝色为 TyPiSet</span>　重合处呈黑色。可单独调整两边的页码。</figcaption>
<canvas></canvas></figure>
<figure hidden><figcaption>原稿</figcaption><img alt="原稿"></figure>
<figure hidden><figcaption>TyPiSet</figcaption><img alt="排版稿"></figure></main>
<script>
const data=DATA, $=id=>document.getElementById(id), inputs=[$('a'),$('b')];
const images=[...document.images], out=document.querySelector('canvas');
for(const key of Object.keys(data)) $('paper').add(new Option(key,key));
let version=0;
async function draw(){
 const v=++version, docs=data[$('paper').value], split=$('mode').selectedIndex;
 $('diff').hidden=!!split;
 images.forEach((im,i)=>{
   im.parentElement.hidden=!split;
   let p=inputs[i]; p.max=docs[i].length;
   p.value=Math.max(1,Math.min(Math.round(+p.value),+p.max));
   im.src='data:image/jpeg;base64,'+docs[i][p.value-1];
 });
 if(split)return;
 await Promise.all(images.map(im=>im.decode().catch(()=>{})));
 if(v!==version)return;
 const w=out.width=Math.max(...images.map(im=>im.naturalWidth));
 const h=out.height=Math.max(...images.map(im=>im.naturalHeight));
 const ctx=out.getContext('2d',{willReadFrequently:true});
 const [a,b]=images.map(im=>{
   ctx.fillStyle='white';ctx.fillRect(0,0,w,h);ctx.drawImage(im,0,0);
   return ctx.getImageData(0,0,w,h);
 });
 for(let i=0;i<a.data.length;i+=4){
   const x=a.data[i], y=b.data[i];
   a.data[i]=y; a.data[i+1]=Math.round(x*(0.6+0.4*y/255)); a.data[i+2]=x;
 }
 ctx.putImageData(a,0,0);
}
$('paper').onchange=()=>{inputs.forEach(p=>p.value=1);draw()};
for(const el of [...inputs,$('mode')]) el.onchange=draw;
for(const [i,id] of ['prev','next'].entries()) $(id).onclick=()=>{
 inputs.forEach(p=>p.value=+p.value+2*i-1);draw();window.scrollTo(0,0)
};
$('size').onclick=()=>document.querySelector('main').classList.toggle('zoom');
draw();
</script></html>"""


def previews(path):
    with pymupdf.open(path) as doc:
        for page in doc:
            pix = page.get_pixmap(matrix=pymupdf.Matrix(1.5, 1.5), colorspace=pymupdf.csGRAY)
            yield base64.b64encode(pix.tobytes("jpg", jpg_quality=86)).decode("ascii")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("original", "rendered", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    pairs = {}
    for pdf in sorted(args.original.glob("*.pdf")):
        pairs[pdf.stem] = [list(previews(p)) for p in (pdf, args.rendered / pdf.name)]
    if not pairs:
        parser.error("No PDFs in original folder")
    payload = json.dumps(pairs).replace("<", "\\u003c")
    args.output.write_text(HTML.replace("DATA", payload), encoding="utf-8")
