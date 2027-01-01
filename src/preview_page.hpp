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
canvas{display:block;width:100%;height:100%}
</style>
<header><strong>TyPiSet</strong><output>Building…</output>
<a hidden download="preview.pdf" href="/preview.pdf">Download PDF</a></header>
<main aria-label="Document preview"></main>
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
let shown;
async function refresh() {
  try {
    const response = await fetch('/state', {headers:{'X-TyPiSet':'preview'}});
    if (!response.ok) throw new Error();
    const version = response.headers.get('X-Version');
    const error = await response.text();
    if (version && version !== '0' && version !== shown) {
      const pages = await fetch('/pages');
      if (!pages.ok || pages.headers.get('X-Version') !== version) throw new Error();
      reconcile(await pages.json());
      document.querySelector('a').hidden = false;
      shown = version;
    }
    statusLine.className = error ? 'error' : '';
    statusLine.textContent = error || 'Live · revision ' + version;
  } catch {
    statusLine.className = 'error';
    statusLine.textContent = 'Disconnected · retrying…';
  }
  setTimeout(refresh, 250);
}
refresh();
</script>)HTML";
} // namespace typiset
