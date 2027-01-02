<div align="center">
  <img src="assets/readme/banner.png" alt="Tyπ" width="100%">
  <p><strong>One research manuscript. Precise print pages and layouts that adapt to smaller screens.</strong></p>
  <p><a href="README.zh-CN.md">简体中文</a> · <a href="docs/README.md">Documentation</a> · <a href="examples/README.md">Examples</a> · <a href="docs/ROADMAP.md">Roadmap</a></p>
</div>

## What is TyPiSet?

TyPiSet is a C++20 compiler and layout engine for research documents. It compiles a semantic Markdown manuscript into a portable `.typs` file, then lays that file out for a requested page size and exports PDF. The author writes the paper once; a publisher can choose a fixed two-column print layout, and a reader can request a narrower layout from the same compiled document.

## Why another typesetting system?

A fixed PDF preserves its printed page but is uncomfortable to read on a small screen. Scaling the page shrinks every line, equation, and caption. TyPiSet keeps the document's reading order, structure, and references separate from page coordinates, so the layout can be recalculated for a different target. Exact page profiles remain available when a journal needs stable print geometry.

The compiler and reader are separate. The compiler resolves source syntax, styles, images, math, and fonts. The standalone reader can lay out and export the compiled document without the author's build script or installed source fonts. The current project is a **0.1.0 prototype**: PDF is the output backend, and the `.typs` binary format is experimental.

## Highlights

- **One source, several page sizes.** Select an exact publication profile or reflow to a narrow, single-column page.
- **Academic structure.** Articles, sections, equations, figures, tables, code, citations, bibliographies, and cross-references are represented as document elements.
- **Portable typography.** Embedded font subsets, OpenType shaping, bidirectional text handling, and vector math travel with the compiled document.
- **Programmable styling.** Page profiles and element rules can be expressed with the supported Sass and CSS-like properties; an optional QuickJS build script can prepare the manuscript.
- **Incremental rebuilds.** `typiset build ... --watch` rebuilds after direct source input changes and reuses eligible text and layout work.

## Write and style a paper

A TyPiSet Markdown file describes the paper, without fixing its page size. References use stable identifiers, so they still point to the right element after reflow:

```md
@article

# A Sample Paper
@author Ada Example
@abstract A short summary of the paper.

## Method

@figure #pipeline The processing pipeline
  profile.png | width=90% | caption=bottom

See [#pipeline] for the workflow.
```

A style sheet controls typography and can add publication-specific profiles when needed. The content source remains independent of the output surface:

```scss
h2 { font-size: 12pt; }
section > p {
  line-height: 1.2;
  text-indent: 10pt;
}
figure { margin-top: 8pt; margin-bottom: 8pt; }
```

At export time, `--target` supplies the requested page dimensions. An exact profile can preserve a journal layout; other sizes use the reader's fallback layout and reflow the same compiled content.

TyPiSet implements a documented subset of Markdown, Sass, and CSS-like layout properties, rather than every rule from those languages. See the [authoring reference](docs/MARKDOWN.md), [style examples](examples/README.md), and [conference templates](examples/CONFERENCE.md) for supported syntax.

## A complete paper

The [TyPiSet system paper](examples/readme-paper.md) introduces the compiler, layout engine, typography, and PDF workflow. It is a **five-page, two-column A4 paper** with equations, a figure, a table, code, citations, and cross-references. [Open the complete PDF](assets/readme/english-paper-a4.pdf).

<div align="center">
  <img src="assets/readme/english-paper-a4-page-1.png" alt="TyPiSet system paper, page 1" width="220">
  <img src="assets/readme/english-paper-a4-page-2.png" alt="TyPiSet system paper, page 2" width="220">
  <img src="assets/readme/english-paper-a4-page-3.png" alt="TyPiSet system paper, page 3" width="220">
  <img src="assets/readme/english-paper-a4-page-4.png" alt="TyPiSet system paper, page 4" width="220">
  <img src="assets/readme/english-paper-a4-page-5.png" alt="TyPiSet system paper, page 5" width="220">
</div>

## Binary packages

Download an archive for your OS and CPU from [GitHub Releases](https://github.com/sunxfancy/TyPiSet/releases) when available. Check it against `SHA256SUMS`, extract the whole folder and follow the [quick start](docs/QUICKSTART.md). Pull requests and pushes to main also produce temporary test packages under Actions. See the [release guide](docs/RELEASE.md) for prerequisites and the tag process.

## Build and use

Requires CMake 3.28+ and a C++20 toolchain. The first configure downloads pinned dependencies. From the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
./build/typiset build examples/readme-paper.md paper.typs --style examples/readme-paper.scss
./build/typiset export paper.typs print.pdf --target 595x842 --format pdf
./build/typiset export paper.typs reading.pdf --target 280x540 --format pdf
```

On Windows with Visual Studio, use `build\\Release\\typiset.exe` in place of `./build/typiset`. For more build options, see the [module guide](cmake/README.md).

### Start a project

Choose `article` for a single-column article, `textbook` for chapters with worked examples and exercises, or `acm` and `ieee` for conference drafts. Use a new directory. Existing directories are left untouched.

```sh
./build/typiset init --list
./build/typiset init article my-article
./build/typiset preview my-article
```

When given a project directory, preview opens `paper.md` and loads `paper.scss`. Use `--style` to override the stylesheet. The generated README includes build and export commands for A4 and phone layouts. Conference projects also include a review script.

### Live preview

Run `./build/typiset preview examples/readme-paper.md --style examples/readme-paper.scss` and open the printed loopback URL in a recent Chrome, Edge or Firefox browser. Use **Download PDF** to save the current result. Ctrl+C stops the server. Use only trusted projects on a trusted machine. Other local users can access the preview.

The default target is A4 (595×842 points). Add `--target 280x540` for a phone or `--port 8080` for a fixed port. While open, the page polls every 250 ms for changes to the manuscript and explicitly supplied input files. Only pages near the viewport are loaded. Unchanged pages retain their canvases across edits while visible. The reader follows a moved page or falls back to the same page number and relative offset, clamped to the last page. Errors leave the previous PDF available. Restart for changes to indirect dependencies such as images or imported styles.

Click a rendered paragraph to show its Markdown in the read-only **Source** pane. Click a block's first source line or enter its line number and press **Locate** to jump back. Mapping uses block starts, so wrapped text points to the same line. Generated content and some composite objects have no mapping. On failure the preview and source stay on the last successful revision. The diagnostic describes the failed build and includes the file, line, column and hint when available. The local service exposes the manuscript to other users on this machine.

Keep the bundled `pdfjs/` directory beside the executable when moving it. Rendering works offline. The server still produces a full PDF and individual page PDFs. Download the full PDF for text selection and links.

## For developers

The [compiler](src/compiler.cpp) parses source and produces `.typs`; the [layout engine](src/layout.cpp) selects page geometry and places content; the [PDF backend](src/pdf.cpp) writes the result. Start with the [public C++ interface](include/typiset/typiset.hpp), [architecture and module guide](cmake/README.md), and [examples](examples/README.md). Run `ctest --test-dir build -C Release --output-on-failure` after building. [CI](.github/workflows/ci.yml) covers Windows, macOS, and Linux.

Project code and documentation are [MPL-2.0](LICENSE); original [examples and templates](examples/LICENSE) are MIT. See the [brand policy](TRADEMARKS.md) and [third-party notices](THIRD_PARTY_NOTICES.md).

[C++ API](docs/IR.md) · [Module guide (Chinese)](docs/MODULES.zh-CN.md)
