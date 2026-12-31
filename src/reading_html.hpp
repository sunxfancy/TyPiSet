#include <fstream>
#include "reading_media.hpp"
#pragma once
#include "source_trace.hpp"
#include <algorithm>
#include <sstream>

namespace typiset {
inline std::string reading_html(const QueryView& view,
                                ReadingMode mode,
                                int width,
                                PublicationReader& reader,
                                const std::filesystem::path& input,
                                const std::string& limit) {
    const std::vector<std::string> levels{"revision", "section", "block", "line", "source"};
    auto selected = std::find(levels.begin(), levels.end(), limit);
    if (selected == levels.end()) {
        throw Error(ErrorCode::argument, "expected revision, section, block, line or source");
    }
    const auto depth = static_cast<size_t>(selected - levels.begin());
    std::optional<SourceTrace> legacy;
    bool has_map = false;

    struct Context {
        std::string key, title;
        size_t block;
        PassageSource source;
        std::vector<SourceTrace::Range> ranges;
    };

    std::vector<Context> context;
    std::optional<DocumentSnapshot> snapshot;
    for (const auto& p : view.passages()) {
        Context c{};
        if (depth >= 1) {
            if (context.empty() || p.source != view.passages()[context.size() - 1].source) {
                snapshot.emplace(reader.load({p.ref.document, p.ref.revision}));
            }
            c.block = snapshot->resolve(p.ref);
            const auto& blocks = snapshot->view().document().blocks;
            auto section = blocks[c.block].level ? std::optional<size_t>(c.block)
                                                 : snapshot->extent(c.block).parent;
            while (section && !blocks[*section].level) {
                section = snapshot->extent(*section).parent;
            }
            if (section) {
                c.key = snapshot->key(*section);
                c.title = blocks[*section].text.substr(0, 256);
                while (!c.title.empty() && c.title.size() < blocks[*section].text.size() &&
                       (blocks[*section].text[c.title.size()] & 0xc0) == 0x80) {
                    c.title.pop_back();
                }
            }
        }
        if (depth >= 2) {
            c.source = reader.source(p.ref);
            if (depth == 4) {
                if (c.source.ranges.empty() && reader.entries().size() == 1 &&
                    c.source.origin.node.empty()) {
                    if (!legacy) {
                        legacy.emplace();
                        std::ifstream file(input, std::ios::binary);
                        char header[12];
                        if (file.read(header, 12) && is_book({header, 12})) {
                            legacy = read_trace(input);
                        }
                    }
                    c.source.file = legacy->file;
                    c.ranges = legacy->blocks[c.block];
                }
                std::istringstream in(c.source.ranges);
                SourceTrace::Range range{};
                while (in >> range.end >> range.line >> range.exact) {
                    if (!range.line || (!c.ranges.empty() && c.ranges.back().end >= range.end)) {
                        throw Error(ErrorCode::reading, "invalid source ranges");
                    }
                    c.ranges.push_back(range);
                }
                has_map |= !c.ranges.empty();
            }
        }
        context.push_back(std::move(c));
    }
    if (depth == 4 && !has_map) {
        throw Error(ErrorCode::argument, "no matching source map; rebuild with --trace source");
    }
    snapshot.reset();
    const auto flow = continuous(view, mode, {width});
    std::ostringstream out;
    auto escape = [&](std::string_view text) {
        html_text(out, text);
    };
    out << R"HTML(<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>TyPiSet · 阅读</title>
<style>
body{margin:0;color:#203730;background:#faf9f4;font:18px/1.7 Georgia,serif}
header{position:sticky;top:0;background:#173e37;color:white;display:flex;align-items:center;
 gap:12px;flex-wrap:wrap;padding:12px 5%;font:14px system-ui;z-index:1}
strong{font:bold 22px Georgia;margin-right:auto}
select,button{font:inherit;color:#173e37;background:#faf9f4;border:0;border-radius:5px;padding:6px}
output{font-size:13px;color:#cde4d8;min-width:9em}
main{margin:2rem auto;padding:0 5% 80vh;overflow-wrap:anywhere}
section{display:grid;gap:1em}
small{color:#42675c;font:14px/1.6 system-ui;margin-top:1.4em}
canvas{width:100%;height:auto}svg{max-width:100%;vertical-align:middle}section>*{min-width:0}.tabular{font-family:monospace;background:#edf2ef}
span{white-space:pre-wrap}
span:hover,span.selected{background:#e0ecdc}
</style>
<header><strong>TyPiSet</strong>
<label>阅读进度 <select id="depth">)HTML";
    const char* names[] = {"文档修订", "章节", "内容块", "排版行", "源码行"};
    for (size_t i = 0; i <= depth; ++i) {
        out << "<option value=\"" << levels[i] << "\"" << (i == depth ? " selected" : "") << ">"
            << names[i] << "</option>";
    }
    out << R"HTML(<option value="off">关闭并清除</option>
</select></label><button id="clear">清除位置</button><output></output>
<label>来源追踪 <select id="inspect"></select></label></header>
<aside style="position:fixed;bottom:0;left:0;right:0;background:#173e37;color:white;padding:10px 5%;font:14px system-ui;overflow-wrap:anywhere" hidden></aside>
<main style="max-width:)HTML"
        << width * 1.5 << "px\">";
    const auto columns = reading_columns(view, mode, {width});
    std::vector<size_t> formula_index(context.size());
    for (size_t i = 0; i < flow.lines.size(); ++i) {
        const auto& origin = flow.origins[i];
        if (!i || origin.top != flow.origins[i - 1].top) {
            out << "<section style=\"grid-template-columns:repeat(" << columns << ",1fr)\">";
        }
        const auto& p = view.passages()[origin.passage];
        out << (origin.label ? "<small" : "<span")
            << " style=\"grid-column:" << (columns == 1 ? 1 : p.source + 1) << "\"";
        if (!origin.label && flow.lines[i].draw_width) {
            out << ">";
            reading_image(out, flow.lines[i].image);
            out << "</span>";
            if (i + 1 == flow.lines.size() || origin.top != flow.origins[i + 1].top) {
                out << "</section>";
            }
            continue;
        }
        if (p.block.role == Role::table_head || p.block.role == Role::table_row) {
            out << " class=\"tabular\"";
        }
        if (auto pos = origin.capture()) {
            out << " data-doc=\"";
            escape(pos->ref.document);
            out << "\" data-rev=\"";
            escape(pos->ref.revision);
            out << "\"";
            const auto& c = context[origin.passage];
            if (depth >= 1) {
                out << " data-section=\"";
                escape(c.key);
                out << "\" data-title=\"";
                escape(c.title);
                out << "\"";
            }
            if (depth >= 2) {
                out << " data-node=\"";
                escape(pos->ref.node);
                out << "\"";
            }
            if (depth >= 3) {
                out << " data-start=\"" << *pos->byte << "\" data-end=\"" << origin.end << "\"";
            }
            if (!c.source.origin.node.empty()) {
                out << " data-origin=\"";
                escape(c.source.origin.document + " @ " + c.source.origin.revision + " / " +
                       c.source.origin.node);
                out << "\"";
            }
            if (!c.ranges.empty()) {
                const auto& ranges = c.ranges;
                auto r = std::upper_bound(
                    ranges.begin(),
                    ranges.end(),
                    origin.begin,
                    [](size_t offset, const auto& item) { return offset < item.end; });
                out << " data-file=\"";
                escape(c.source.file);
                out << "\" data-map=\"";
                for (; r != ranges.end(); ++r) {
                    out << r->end << ',' << r->line << ',' << r->exact << ' ';
                    if (r->end >= origin.end) {
                        break;
                    }
                }
                out << "\"";
            }
        }
        out << ">";
        if (origin.label && depth < 3) {
            escape(p.ref.document);
            out << " @ ";
            escape(p.ref.revision);
        } else {
            if (origin.label) {
                escape(flow.lines[i].text);
            } else {
                html_inline(out, flow.lines[i].text, p.block, formula_index[origin.passage]);
            }
        }
        out << (origin.label ? "</small>" : "</span>");
        if (i + 1 == flow.lines.size() || origin.top != flow.origins[i + 1].top) {
            out << "</section>\n";
        }
    }
    out << R"HTML(</main>
<script>
'use strict';
)HTML" << media_script
        << R"HTML(
history.scrollRestoration = 'manual';
const key = 'typiset.position.v1/' + location.pathname;
const depth = document.querySelector('#depth'), statusBox = document.querySelector('output');
const header = document.querySelector('header'), lines = document.querySelectorAll('[data-doc]');
const inspect = document.querySelector('#inspect'), panel = document.querySelector('aside');
for (const option of depth.options)
    if (option.value !== 'off') inspect.add(option.cloneNode(true));
let timer, dirty = false, preferred = null, clicked = null, offset = 0;
function sourceAt(d, byte) {
    if (!d.map) return;
    return d.map.trim().split(' ').map(s => s.split(',').map(Number)).find(r => byte < r[0]);
}
function showOrigin() {
    if (!clicked) return;
    const d = clicked.dataset, level = inspect.selectedIndex;
    const parts = [d.doc + ' @ ' + d.rev];
    if (level >= 1) parts.push(d.title || d.section || '文档根');
    if (level >= 2) parts.push('块 ' + d.node);
    if (level >= 2 && d.origin) parts.push(d.origin);
    if (level >= 3) parts.push('UTF-8 [' + d.start + ', ' + d.end + ')');
    if (level >= 4) {
        const r = sourceAt(d, offset);
        parts.push(r ? (r[2] ? '源码 ' : '来源块起始行 ') + d.file + ':' + r[1] : '无源码映射');
    }
    panel.textContent = parts.join('  ›  ') + '    ×';
    panel.hidden = false;
}
inspect.onchange = showOrigin;
panel.onclick = () => { panel.hidden = true; clicked = null; };
function report(text) { statusBox.textContent = text; }
function selectLine(line) {
    preferred?.classList.remove('selected');
    preferred = line;
    preferred?.classList.add('selected');
}
function write(position) {
    dirty = false;
    clearTimeout(timer);
    try {
        localStorage.setItem(key, JSON.stringify({depth:depth.value, position}));
        report(depth.value === 'off' ? '已关闭' : position ? '已保存到本机' : '已清除位置');
    } catch { report('无法保存，请检查浏览器设置'); }
}
function save() {
    if (depth.value === 'off') return;
    const top = header.getBoundingClientRect().bottom;
    let lo = 0, hi = lines.length;
    while (lo < hi) {
        const mid = (lo + hi) >>> 1;
        if (lines[mid].getBoundingClientRect().bottom <= top) lo = mid + 1;
        else hi = mid;
    }
    const line = preferred || lines[Math.min(lo, lines.length - 1)];
    if (!line) return;
    const d = line.dataset, pos = {doc:d.doc, rev:d.rev};
    if (depth.value === 'section') pos.section = d.section;
    if (depth.selectedIndex >= 2) pos.node = d.node;
    if (depth.selectedIndex >= 3) pos.byte = Number(d.start);
    if (depth.value === 'source') {
        const byte = preferred && preferred === clicked ? offset : pos.byte;
        const r = sourceAt(d, byte);
        if (r) {
            pos.file = d.file;
            pos.line = r[1];
            pos.byte = byte;
        }
    }
    write(pos);
}
function restore() {
    const saved = JSON.parse(localStorage.getItem(key));
    if (!saved) return;
    if (!Array.from(depth.options).some(o => o.value === saved.depth))
        return report('原记录超出追踪层级');
    depth.value = saved.depth;
    if (depth.value === 'off') return report('已关闭');
    const p = saved.position;
    if (!p) return;
    for (const line of lines) {
        const d = line.dataset;
        if (d.doc !== p.doc || d.rev !== p.rev) continue;
        if (depth.value === 'section' && d.section !== p.section) continue;
        if (depth.selectedIndex >= 2 && d.node !== p.node) continue;
        if (depth.value === 'source' && p.file &&
            (p.file !== d.file || sourceAt(d, p.byte)?.[1] !== p.line)) continue;
        if (depth.selectedIndex >= 3 && !(p.byte === +d.start ||
            (+d.start < p.byte && p.byte < +d.end))) continue;
        selectLine(line);
        report('已恢复阅读位置');
        scrollBy(0, Math.floor(line.getBoundingClientRect().top - header.offsetHeight));
        return;
    }
    report('未找到原位置');
}
depth.onchange = () => {
    if (depth.value === 'off') { selectLine(null); write(null); }
    else save();
};
document.querySelector('#clear').onclick = () => { selectLine(null); write(null); };
document.querySelector('main').onclick = e => {
    if (e.target.closest('[data-doc]') && !String(getSelection())) {
        clicked = e.target.closest('[data-doc]');
        offset = Number(clicked.dataset.start);
        const caret = document.caretPositionFromPoint?.(e.clientX, e.clientY);
        const range = !caret && document.caretRangeFromPoint?.(e.clientX, e.clientY);
        const node = caret?.offsetNode || range?.startContainer;
        if (node && node.nodeType===Node.TEXT_NODE && node.parentNode===clicked) {
            let prefix = node.data.slice(0, caret?.offset ?? range.startOffset);
            for (let prev=node.previousSibling;prev;prev=prev.previousSibling)
                prefix = (prev.nodeType===Node.TEXT_NODE ? prev.data : '\x01') + prefix;
            offset = Math.min(+clicked.dataset.end - 1, offset + new TextEncoder().encode(prefix).length);
        }
        showOrigin();
        if (depth.value === 'off') return;
        selectLine(clicked);
        save();
    }
};
addEventListener('pagehide', () => { if (dirty) save(); });
try { restore(); } catch { report('无法读取本机记录'); }
requestAnimationFrame(() => addEventListener('scroll', () => {
    if (depth.value === 'off') return;
    selectLine(null);
    dirty = true;
    clearTimeout(timer);
    timer = setTimeout(save, 180);
}));
</script></html>)HTML";
    return out.str();
}
} // namespace typiset
