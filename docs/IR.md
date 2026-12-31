# C++ in-memory document IR

[简体中文](IR.zh-CN.md) · [Documentation](README.md) · [Cascade](CASCADE.md) · [Document format](FORMAT.md) · [Public API](../include/typiset/typiset.hpp)

`DocumentIR` is a build snapshot after selector matching. It owns the nodes, text, attributes, matched rules and SCSS profiles. The QuickJS context has already been released on return. The existing `compile()` entry point follows the same two steps.

## C++20 quick start

Link against `typiset_compiler`. Readers that only decode, lay out and export existing documents can link against `typiset_engine` alone. Use `compile(markdown)` for a document or `compile_snapshot` to keep both the IR and the document from a single script evaluation.

~~~cpp
#include <typiset/book.hpp>

auto make_book() {
    using namespace typiset;
    CompileOptions options;
    options.root = ".";
    options.styles.css = "p { text-align: right; }";
    auto snapshot = compile_snapshot("## Heading\n\nFirst paragraph.", options);
    return encode_book(snapshot, {.targets = {{320, 480}, {595, 842}}});
}
~~~

`CompileOptions` owns its script, styles, root, packages and font paths. Reuse it across calls. Use path lists such as `options.fonts.bold` for individual faces and `PackageKind::bibliography` for bibliography packages. The per-call root replaces the thread default. C++20 designated initializers follow declaration order.

Styles are grouped by purpose. Examples include `appearance.paragraph.alignment = TextAlign::center`, `appearance.paragraph.white_space = WhiteSpace::pre` and `appearance.breaks.widows = 2`. Paragraph margins use points, with negative values for automatic spacing. Letter and word spacing use thousandths of a point. Use `auto [bytes, stats] = merge_publications(paths)` for publication data and counters. Reader views borrow their underlying storage.

## Edit the IR before layout

~~~cpp
#include <typiset/typiset.hpp>

void example() {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "p {font-size:12pt;} @media (max-width:360pt){p{font-size:10pt;}}";
    auto ir = compile_ir("First paragraph.", {.styles = sheet});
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

## Diagnostics

Catch [typiset::Error](../include/typiset/error.hpp) for project diagnostics. Branch on `error.code()`, use `error.what()` for display, or copy `error.diagnostic()` to retain its message and location. Standard exceptions such as allocation failure can still propagate. `error_name(code)` returns the CLI identifier, including `argument`, `range`, `io`, `source`, `script`, `math`, `layout` and `pdf`.

Run `typiset --diagnostics=json build paper.md paper.typs` to receive an error object on stderr. Invalid usage exits with 2 and execution failures with 1. The object contains `code`, `message` and any available `source`, `line`, `column` and `byte_offset`. Lines and columns start at one. Input validation counts Unicode scalars and reports zero-based byte offsets after removing a leading UTF-8 BOM, before newline normalization. Script grammar columns use UTF-16 units. The source label `expanded` refers to expanded document lines.

### Collecting diagnostics

Use `auto report = typiset::compile_report(markdown, options)` to collect independent issues in one build. Each entry in `report.diagnostics` has a `severity` and may have a `suggestion`. A successful `report.result` contains the complete snapshot, even when headings skip levels or the input contains an embedded BOM. Input validation collects malformed UTF-8 and control characters before script evaluation. Equation and footnote checks collect unresolved references. An unrecoverable failure ends the current stage and leaves the result empty. The compiler reports truncation after 20 warnings or 100 recoverable errors.

The CLI uses this API for builds. JSON diagnostics on stderr are absent for clean builds, a single object for one issue, or an array for multiple issues. Warnings alone allow output and exit with status 0. Compilation errors leave the destination untouched. The throwing APIs still stop at the first error.
