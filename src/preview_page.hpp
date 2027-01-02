#pragma once

namespace typiset {
constexpr auto kPage = R"HTML(<!doctype html>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>TyPiSet · Live preview</title>
<style>
body{margin:0;display:flex;flex-direction:column;height:100vh;background:#eef1f4;color:#18334a;font:15px system-ui}
header{display:flex;padding:14px 20px;align-items:center;gap:20px;background:white}
strong{font:700 23px Georgia,serif} a{margin-left:auto;color:#075e65}
output{color:#11685c;white-space:pre-wrap;overflow-wrap:anywhere;max-height:25vh;overflow:auto}
output.error{color:#a23120} main{position:relative;overflow:auto;overflow-anchor:none;flex:1;padding:16px}
section{background:white;margin:0 auto 16px;max-width:100%;box-shadow:0 2px 8px #18334a22}
#workspace{display:flex;flex:1;min-height:0}
aside{width:36%;padding:12px;background:white;box-sizing:border-box}
aside:not([hidden]){display:flex;flex-direction:column;gap:10px}
textarea{flex:1;resize:none;border:1px solid #ccd7df;padding:8px;font:14px/22px monospace;color:inherit}
button,input{font:inherit;color:inherit;border:1px solid #bccbd4;border-radius:5px;background:white;padding:5px 9px}
button{cursor:pointer}button[aria-pressed=true]{background:#075e65;color:white}
input{width:5em}form{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
section{position:relative;cursor:crosshair}
section.selected::after{content:"";position:absolute;pointer-events:none;left:var(--x);top:var(--y);
width:24%;height:var(--h);background:#f9b42155;border-left:3px solid #d58512}
@media(max-width:720px){#workspace{flex-direction:column}aside{width:100%;height:34vh}
header{gap:8px;flex-wrap:wrap}textarea{min-height:0}}
canvas{display:block;width:100%;height:100%}
</style>
<header><strong>TyPiSet</strong><output>Building…</output>
<button id="toggle" disabled aria-pressed="false">Source</button>
<a hidden download="preview.pdf" href="/preview.pdf">Download PDF</a></header>
<div id="workspace">
<aside hidden>
<form><label>Line <input required type="number" min="1" value="1"></label><button>Locate</button></form>
<small>Last successful build · select a source line or click a rendered paragraph.</small>
<textarea readonly wrap="off" aria-label="Markdown source" spellcheck="false"></textarea>
<small id="selection" role="status"></small>
</aside>
<main aria-label="Document preview"></main>
</div>
<script type="module">
import {getDocument, GlobalWorkerOptions} from '/pdf.min.mjs';
GlobalWorkerOptions.workerSrc = '/pdf.worker.min.mjs';
const reader = document.querySelector('main');
async function paint(sheet) {
  if (sheet.firstChild || sheet.busy) return;
  sheet.busy = true;
  const task = getDocument({url:'/page/' + sheet.dataset.id, isEvalSupported:false});
  try {
    const doc = await task.promise;
    const page = await doc.getPage(1);
    const box = page.getViewport({scale:1});
    const scale = Math.min(2 * devicePixelRatio, 4096 / Math.max(box.width, box.height));
    const viewport = page.getViewport({scale});
    const canvas = document.createElement('canvas');
    canvas.width = Math.ceil(viewport.width);
    canvas.height = Math.ceil(viewport.height);
    await page.render({canvasContext:canvas.getContext('2d'), viewport}).promise;
    if (sheet.isConnected && sheet.near) sheet.replaceChildren(canvas);
  } catch {
    if (sheet.isConnected) {
      sheet.textContent = 'Page unavailable · retrying…';
      setTimeout(() => {
        sheet.replaceChildren();
        if (sheet.isConnected && sheet.near) paint(sheet);
      }, 1000);
    }
  } finally {
    sheet.busy = false;
    await task.destroy();
  }
}
const observer = new IntersectionObserver(entries => {
  for (const {target, isIntersecting} of entries) {
    target.near = isIntersecting;
    if (isIntersecting) paint(target);
    else target.replaceChildren();
  }
}, {root:reader, rootMargin:'600px'});

function reconcile({ids, width, height}) {
  const old = [...reader.children];
  const top = reader.scrollTop;
  const index = old.findIndex(el => el.offsetTop + el.offsetHeight > top);
  const anchor = old[index];
  const fraction = anchor && (top - anchor.offsetTop) / anchor.offsetHeight;
  const retained = new Map(old.map(el => [Number(el.dataset.id), el]));
  ids.forEach((id, i) => {
    let sheet = retained.get(id);
    if (sheet) {
      retained.delete(id);
    } else {
      sheet = document.createElement('section');
      sheet.dataset.id = id;
      sheet.style.width = width * 4 / 3 + 'px';
      sheet.style.aspectRatio = width + '/' + height;
      observer.observe(sheet);
    }
    sheet.setAttribute('aria-label', 'Page ' + (i + 1));
    if (reader.children[i] !== sheet) reader.insertBefore(sheet, reader.children[i] || null);
  });
  for (const sheet of retained.values()) {
    observer.unobserve(sheet);
    sheet.remove();
  }
  if (anchor && ids.length) {
    const next = anchor.isConnected ? anchor : reader.children[Math.min(index, ids.length - 1)];
    reader.scrollTop = next.offsetTop + fraction * next.offsetHeight;
  }
}

const statusLine = document.querySelector('output');
const toggle = document.querySelector('#toggle');
const panel = document.querySelector('aside');
const source = document.querySelector('textarea');
const number = document.querySelector('input');
const selection = document.querySelector('#selection');
let shown, mapping, dimensions;
function clearSelection() {
  reader.querySelector('.selected')?.classList.remove('selected');
  selection.textContent = '';
}
function reveal(row, scroll) {
  clearSelection();
  const [line, index, x, y, size] = row;
  const sheet = reader.children[index];
  if (!sheet || line > mapping.starts.length) return;
  sheet.classList.add('selected');
  sheet.style.setProperty('--x', x / dimensions.width * 100 + '%');
  sheet.style.setProperty('--y', (y - size) / dimensions.height * 100 + '%');
  sheet.style.setProperty('--h', Math.max(size, 6) / dimensions.height * 100 + '%');
  if (scroll) {
    reader.scrollTop = sheet.offsetTop + sheet.offsetHeight * y / dimensions.height - reader.clientHeight / 2;
  }
  number.value = line;
  selection.textContent = 'Line ' + line + ' · Page ' + (index + 1);
  source.focus({preventScroll:true});
  source.setSelectionRange(mapping.starts[line-1], (mapping.starts[line] ?? source.value.length + 1) - 1);
  source.scrollTop = (line - 1) * 22 - source.clientHeight / 2;
}
function locate(line) {
  if (!mapping) return;
  const row = mapping.rows.find(r => r[0] === line);
  if (row) return reveal(row, true);
  clearSelection();
  selection.textContent = 'No mapped block starts on this line.';
}
document.querySelector('form').onsubmit = event => {
  event.preventDefault();
  locate(Number(number.value));
};
source.onclick = () => locate(source.value.slice(0, source.selectionStart).split('\n').length);
async function loadMapping() {
  const response = await fetch('/source', {headers:{'X-TyPiSet':'preview'}});
  if (!response.ok || response.headers.get('X-Version') !== shown) throw new Error();
  const data = await response.json();
  source.value = data.text;
  const starts = [0];
  for (const match of source.value.matchAll(/\n/g)) starts.push(match.index + 1);
  number.max = starts.length;
  mapping = {rows:data.rows, starts};
}
toggle.onclick = () => {
  panel.hidden = !panel.hidden;
  toggle.setAttribute('aria-pressed', String(!panel.hidden));
  if (panel.hidden) clearSelection();
};
reader.onclick = event => {
  const sheet = event.target.closest('section');
  if (!sheet || !mapping) return;
  const box = sheet.getBoundingClientRect();
  const x = (event.clientX - box.left) / box.width * dimensions.width;
  const y = (event.clientY - box.top) / box.height * dimensions.height;
  const index = Array.prototype.indexOf.call(reader.children, sheet);
  let nearest, distance = Infinity;
  for (const row of mapping.rows) {
    if (row[1] !== index) continue;
    const dy = Math.abs(row[3] - row[4] / 2 - y);
    if (dy > Math.max(12, row[4])) continue;
    const score = dy + Math.abs(x - row[2]) * (x < row[2] - 4 ? 1 : 0.025);
    if (score < distance) {
      nearest = row;
      distance = score;
    }
  }
  if (panel.hidden) toggle.click();
  if (nearest) reveal(nearest, false);
  else {
    clearSelection();
    selection.textContent = 'No source location here.';
  }
};
function describe(issue) {
  const location = [issue.source, issue.line, issue.column].filter(Boolean).join(':');
  return [issue.severity + ' [' + issue.code + ']', location, issue.message,
          issue.suggestion && 'Hint: ' + issue.suggestion].filter(Boolean).join(' · ');
}
async function refresh() {
  try {
    const response = await fetch('/state', {headers:{'X-TyPiSet':'preview', Accept:'application/json'}});
    if (!response.ok) throw new Error();
    const version = response.headers.get('X-Version');
    const error = await response.json();
    if (version && version !== '0' && version !== shown) {
      const pages = await fetch('/pages');
      if (!pages.ok || pages.headers.get('X-Version') !== version) throw new Error();
      dimensions = await pages.json();
      reconcile(dimensions);
      clearSelection();
      mapping = null;
      source.value = '';
      toggle.disabled = true;
      document.querySelector('a').hidden = false;
      shown = version;
    }
    if (shown && !mapping) {
      await loadMapping();
      toggle.disabled = false;
    }
    statusLine.className = error ? 'error' : '';
    statusLine.textContent = error ? describe(error) : 'Live · revision ' + version;
  } catch {
    statusLine.className = 'error';
    statusLine.textContent = 'Disconnected · retrying…';
  }
  setTimeout(refresh, 250);
}
refresh();
</script>)HTML";
} // namespace typiset
