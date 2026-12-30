# C++ in-memory document IR

[简体中文](IR.zh-CN.md) · [Documentation](README.md) · [Cascade](CASCADE.md) · [Document format](FORMAT.md) · [Public API](../include/typiset/typiset.hpp)

`DocumentIR` is a build snapshot after selector matching. It owns the nodes, text, attributes, matched rules and SCSS profiles. The QuickJS context has already been released on return. The existing `compile()` entry point follows the same two steps.

~~~cpp
#include <typiset/typiset.hpp>

void example() {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "p {font-size:12pt;} @media (max-width:360pt){p{font-size:10pt;}}";
    auto ir = compile_ir("First paragraph.", "", sheet);
    auto& paragraph = ir.nodes.at(ir.nodes.at(0).children.at(0));
    paragraph.text = "Revised paragraph.";
    auto small = paragraph.css.resolved({320, 600});
    auto document = lower_ir(ir);
    auto narrow = layout(document, {320, 600});
    auto wide = layout(document, {595, 842});
    auto bytes = encode(document);
}
~~~

## Inspection and editing

- `nodes[0]` is `document`. A `NodeId` indexes the current compilation only. `children` holds ordered child IDs. `parent` is the parent ID, with zero for the root. Never use these indices as durable bookmarks.
- `XmlNode.css` holds folded base styles and ordered `StyleRule` candidates. Each rule has a `condition` and a `declaration`. `resolved(target)` returns a new appearance without changing the candidates. C++ callers accessing the former flat fields should use paths such as `rule.condition.min_width` and `rule.declaration.value`.
- `flow` follows the order fed into block parsing. Ordinary prose reads its node text. A prefix carries heading or component information. Inline markup and raw syntax can retain transformed text in `payload`. `content(ir.nodes)` returns the effective line body. Raw lines without an element also use node zero.
- `lower_ir()` reads current node styles and text, handles article structure, math, images and fonts and produces a reusable `Document`. Relative images resolve under `root`. Editing plain text or already matched node rules requires no script execution. Recompile with `compile_ir()` after changing selectors, structure, inheritance sources or inline markup. Lowering does not rematch or invoke hooks.

## Persistence boundary

`dump_xml()` pretty-prints the element tree for inspection and for the [`<<<` / `>>>` conversion fixtures](CONVERT.md).

`DocumentIR` belongs to compilation. `decode()` loads the layout-ready `Document` with available conditional declarations. It cannot recover source XML, selectors or scripts. TYPS v1–v14 wire layouts are unchanged. Inline span color and underline use v16. The current implementation materializes the full tree and blocks. [On-demand reads and checkpoints](PAGING.md) remain separate work.
