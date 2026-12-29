# Tyπ · TyPiSet

[English](README.md) · [简体中文](README.zh-CN.md)

**Compile a paper once. Keep its print layout and reflow it for smaller screens.**

TyPiSet is a C++20 document compiler and layout engine. A `.typs` file carries reading order, semantic blocks and layout constraints. The reader supplies page dimensions. A publisher can specify an exact two-column profile for a journal while leaving other sizes free to reflow.

**Prototype · 0.1.0** — The sample builds and exports on Windows with MSVC. [CI](.github/workflows/ci.yml) targets Windows, macOS and Linux. The macOS and Linux jobs have yet to be verified. The binary format is experimental.

## Try one paper at two sizes

From the repository root, use CMake 3.28+ and a C/C++ toolchain with C++20 support. The first configure downloads pinned, SHA-256-verified source archives for [QuickJS-NG](https://github.com/quickjs-ng/quickjs) and [ZeroErr](https://github.com/sunxfancy/zeroerr). Set `-DBUILD_TESTING=OFF` to omit tests and ZeroErr.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

Put the build output directory on PATH or replace `typiset` below with `./build/typiset` (single configuration) or `.\build\Release\typiset.exe` (Visual Studio). Use fresh output paths. Existing output files are replaced.

```sh
typiset build examples/paper.md paper.typs --script examples/build.js
typiset export paper.typs print.pdf --target 595x842 --format pdf
typiset export paper.typs mobile.pdf --target 320x600 --format pdf
```

The [sample paper](examples/paper.md) starts with `@page 595 842 42 2 10`. The five integers specify width, height, uniform margin, column count and body size. Lengths use points (72 per inch). A 16 pt gutter separates columns.

| Target | Rule | Result for the sample |
| --- | --- | --- |
| 595 × 842 pt | Exact match, 42 pt margins, 10 pt body | One page, two columns |
| 320 × 600 pt | Fallback, 26 pt margins, 12 pt body | Two pages, one column |

Both dimensions must match. A 595 × 841 target uses the fallback unless it has its own profile. Fallback margins are the smallest of 36 pt, width/12 and height/12, rounded down. Duplicate profiles are errors. The output format is independent of page dimensions. PDF is the first backend.

## Parametric styles with Sass

Install Node.js 20.19+ and run the following from the source root. Run npm before CMake configuration to include the style integration test. The CLI uses the build-time source path to locate [the Sass adapter](tools/style.mjs). Keep the checkout available when building styled documents.

```sh
npm ci --ignore-scripts
typiset build examples/paper.md styled.typs --style examples/paper.sass --script examples/build.js
typiset export styled.typs pocket.pdf --target 320x600 --format pdf
```

```sass
$unit: 2pt

@mixin profile($width, $height, $inset, $columns, $body)
  size: $width $height
  margin: $inset * $unit
  column-count: $columns
  font-size: $body * $unit

@page journal
  @include profile(595pt, 842pt, 21, 2, 5)

@page pocket
  @include profile(320pt, 600pt, 9, 1, 7)
```

[Indented Sass](examples/paper.sass) and [SCSS](examples/paper.scss) share a [module](examples/_layout.scss) via `@use`. Both produce the same binary. With a 2 pt unit the pocket profile has an 18 pt margin and 14 pt body. Change the unit to 3 pt to get 27 pt and 21 pt respectively. Recompile to apply changes.

Dart Sass evaluates variables, calculations, functions and mixins. The adapter accepts only complete `@page` blocks with the four fields above. Use whole points and an integer column count. Names are optional labels. Width and height select a profile. Stylesheet rules replace matching Markdown profiles in full. Duplicate dimensions within one source or unsupported declarations fail the build. Element selectors, cascading and media queries are outside this version.

Only resolved numbers enter the existing TYPS profile table. Reading and exporting need neither Node.js nor source styles.

## Journal articles

```sh
typiset build examples/article.md article.typs
typiset export article.typs article.pdf --target 595x842 --format pdf
typiset export article.typs mobile.pdf --target 320x600 --format pdf
```

Start with `@article` on the first nonblank line. See the [complete source](examples/article.md). After the single `#` title, optional one-line fields `@author`, `@affiliation`, `@abstract` and `@keywords` span all columns. Use `##` for numbered sections and `###` for subsections. Do not skip levels. Cite with `[@key]` and supply one `@ref key Bibliography text` line per work. Entries are numbered in first-use order. Missing citations and duplicate definitions are errors.

Article mode measures proportional Times faces, limits word spacing during justification, prefers to keep headings with text, avoids isolated lines when space permits, balances the last columns and adds page numbers. It writes TYPS v2 with a role integer after each block level. Ordinary sources still emit v1. New readers accept both versions. The sample uses printable ASCII and manually formatted bibliography entries. BibTeX import is pending.

## TeX math and JavaScript

[Markdown sample](examples/math.md) · [QuickJS example](examples/math.js) · [Node API](tools/math.mjs)

Use Node.js 20.19+ at build time. Install dependencies before configuring CMake to register the integration tests. The build uses MathJax 4 with the base and AMS packages and New Computer Modern outlines. Keep the source checkout available for the helper.

```sh
npm ci --ignore-scripts
typiset build examples/math.md math.typs --script examples/math.js
typiset export math.typs paper.pdf --target 595x842 --format pdf
typiset export math.typs phone.pdf --target 320x600 --format pdf
```

```js
// QuickJS (build.js)
const { inline, display, ref, render } = typiset.math;
const tex = String.raw`\frac{a+b}{2}`;
const preview = render(tex, { display: true });
markdown + "\n\nFor " + inline("a,b>0") + ", see " + ref("mean") +
  display(tex, { label: "mean" });
```

```js
// Node.js (ES module)
import { renderMath } from "./tools/math.mjs";
const { svg, width, ascent, descent } =
  await renderMath(String.raw`\sqrt{x^2+1}`, { display: true });
```

Write inline math with `$...$` or `\(...\)`. Start a separate line with `$$` or `\[` and close with `$$` or `\]` for display math. A display may span multiple lines. Add `\label{key}` inside to number it. Use `\eqref{key}` in prose, including before the definition. Unlabelled displays are unnumbered.

QuickJS helpers return Markdown fragments. Its synchronous `render` and the asynchronous Node API return SVG and width, ascent and descent in em units. Each explicit QuickJS preview starts a Node process. Prefer the fragment helpers for batch work. The compiler processes the document in a single additional pass and caches identical formulas.

TYPS v3 stores TeX, metrics and vector outlines. Reading and PDF export work offline without JS. The layout keeps each formula together, enlarges line height and scales wide expressions to fit. A document with math uses the proportional layout engine. Without math, existing v1 and v2 files remain unchanged. PDF formulas are outlines, so text extraction omits them. This subset supports fractions, radicals, scripts, sums, integrals and matrices. Full LaTeX documents, arbitrary packages and automatic equation line breaking are outside its scope.

## Architecture

### 1. Parse and compile · `typiset_compiler`

[The compiler](src/compiler.cpp) loads a Markdown file into memory. An optional [build script](examples/build.js) sees the global string `markdown` and must evaluate to a string. Only run trusted scripts. QuickJS-NG is linked on the compiler side. The compiler parses headings and paragraphs, joins soft line breaks, validates page geometry and serializes the result. No script or bytecode enters the package.

[The codec](src/format.cpp) writes the four bytes `TYPS`, version 1, a counted profile table, then a counted sequence of blocks. Each profile contains the five directive fields. Each block stores heading level (0 for paragraphs), byte length and text. Integers are unsigned 32-bit little-endian. The decoder rejects unknown versions, invalid counts, truncated data and trailing bytes.

### 2. Resolve, lay out and render · `typiset_engine`

[Layout](src/layout.cpp) resolves the profile, wraps text, fills columns in reading order and returns positioned lines in page coordinates. [The PDF backend](src/pdf.cpp) consumes those lines. Reader applications can link the engine alone, decode once and reuse the same document across viewport changes. The [public API](include/typiset/typiset.hpp) also supports direct export.

```cpp
#include <typiset/typiset.hpp>

auto render(const std::string& bytes, typiset::Target target) {
    auto document = typiset::decode(bytes);
    return typiset::pdf(typiset::layout(document, target));
}
```

## Fidelity and performance

The authoring preview and export should share the same layout function. [Tests](tests/pipeline.cpp) check profile selection, column changes, byte-identical repeat PDF export in one build, script removal and malformed inputs. An exact profile fixes geometry. Reproducing a publication across engine versions and platforms will also require embedded fonts, versioned shaping rules and reference layout tests.

The current implementation performs a full layout per call. Real-time resizing is a design goal. The next steps are to cache measured paragraphs, invalidate affected pages and benchmark resize latency on long papers before claiming an interactive frame rate.

## Scope

- **Today** — Single-file Markdown subset (ATX headings and paragraphs), printable ASCII, Courier, 1–4 columns, 120–20,000 pt page dimensions. Long words split at character boundaries. Inline Markdown is literal text.
- **Next** — Multi-file projects, XML metadata and element-level styles, compressed resources, Unicode shaping and CJK line breaking.
- **Publication workflow** — Figures, tables, cross-references and configurable pagination, an interactive reader and HTML/EPUB backends.
