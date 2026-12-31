# Tyπ · TyPiSet

[English](README.md) · [简体中文](README.zh-CN.md) · [Documentation](docs/README.md) · [Markdown](docs/MARKDOWN.md) · [Package roadmap](docs/ROADMAP.md) · [27 examples](examples/README.md)

**Compile a paper once. Keep its print layout and reflow it for smaller screens.**

TyPiSet is a C++20 document compiler and layout engine. A `.typs` file carries reading order, semantic blocks and layout constraints. The reader supplies page dimensions. A publisher can specify an exact two-column profile for a journal while leaving other sizes free to reflow.

**Prototype · 0.1.0** — [CI](.github/workflows/ci.yml) builds and tests Windows, macOS and Linux. The binary format is experimental.

See [CMakeLists.txt](CMakeLists.txt) for build targets and the [module guide](cmake/README.md) for configuration and maintenance. Authoring syntax is specified in [TyPiSet Markdown](docs/MARKDOWN.md). The rest of the manuals live in [docs](docs/README.md).

## Watch files and rebuild incrementally

```sh
typiset build paper.md paper.typs --watch
```

Save the Markdown or any explicitly supplied style, script, package, bibliography or font file to rebuild. Errors leave the last successful output in place. Save again to retry. Press Ctrl+C to stop. Indirect inputs such as images and Sass imports do not trigger a rebuild on their own.

Edits to standalone lines of plain prose can update text nodes directly. Eligible lines begin with a Latin letter or common Chinese character and use a limited set of characters and punctuation. Structural changes, markup edits, stylesheet changes, scripts, external packages and complex directives trigger a fresh parse.

The log reports tree reuse (`reused_tree`), distinct reused inline texts and formulas (`reused_paragraphs`, `reused_formulas`) and compressed chunks (`reused_frames`). Articles retain separate measurements and pagination plans per output size, sharing a 32 MiB layout cache budget. The log totals reused measurements (`reused_measurements`) and pagination plans (`reused_plans`) across sizes. Font changes clear the layout cache. Each build resolves references, assembles the pages and writes a complete file. The cache lasts until the process exits.

The log reports `compile_ms` from input processing through TYPS encoding, excluding file watching and output writes. Run `python3 tests/watch_benchmark.py build/typiset` to measure median warm compilation and save-to-output times for two page sizes. The benchmark compares each revision byte for byte with a clean build.

## CFF outlines and grapheme fallback

The [specimen](examples/outlines.md) pairs Source Han Sans CN with Source Serif 4. Its second e has a dot below and its third adds an acute accent. Source Han Sans lacks that dot, so the base and marks move to Source Serif together. Run from the Windows bundle root.

```sh
typiset build examples/outlines.md outlines.typs --style examples/outlines.scss --font fonts/SourceHanSansCN-Regular.otf --font fonts/SourceSerif4-Regular.otf --font-italic fonts/SourceSerif4-It.otf
typiset export outlines.typs outlines.pdf --target 300x640 --format pdf
```

- The compiler accepts OpenType CFF1 and variable CFF2. It pins weights, subsets the font and approximates cubic outlines with TrueType quadratics. Glyph IDs, advances and OpenType layout tables survive conversion. Original hint instructions are discarded. The reader needs no installed source fonts.
- Common combining marks, conjuncts, variation selectors, flags and ZWJ sequences prefer a matching style covering the whole cluster, then a regular face, then per-character fallback. Overlapping regular coverage uses TYPS v13. Full Unicode segmentation conformance, color emoji and all variation glyphs are not guaranteed.
- Run `cmake -P tests/fonts.cmake` and substitute `test-fonts/` for `fonts/`. Configure with `-DTYPISET_CFF_FONTS=test-fonts` to test both CFF flavors and cluster fallback.
- PDF uses ToUnicode for ligatures and ActualText for logical bidi lines. With PyMuPDF 1.26.7, run `python tests/pdf_extract.py --from-dir build` to extract each PDF and compare it with `tests/golden/<name>.txt`. Pass `--update` to rewrite those goldens. Extractors ignoring ActualText, including the tested pypdf version, may misorder bidi text or emit extra characters. Selection highlights can be narrow in some viewers.

## Shaping and bidirectional text

The [multilingual paper](examples/scripts.md) uses [Sass](examples/scripts.scss) and six Noto font files. The Windows bundle includes them. For a source build, run `cmake -P tests/fonts.cmake` to download and verify the fonts, then replace `fonts/` below with `test-fonts/`. Configure with `-DTYPISET_SCRIPT_FONTS=test-fonts` to enable script regression tests.

```sh
typiset build examples/scripts.md scripts.typs --style examples/scripts.scss --font fonts/NotoSerif.ttf --font fonts/NotoSerifSC.ttf --font fonts/NotoSansArabic.ttf --font fonts/NotoSansHebrew.ttf --font fonts/NotoSansDevanagari.ttf --font-italic fonts/NotoSerifItalic.ttf --font-bold fonts/NotoSerif.ttf --font-bold fonts/NotoSerifSC.ttf
typiset export scripts.typs scripts.pdf --target 300x640 --format pdf
```

- HarfBuzz applies OpenType substitution and positioning by face, direction and script. Wrapping preserves glyph clusters. SheenBidi 2.6 resolves paragraph levels and the engine reorders each line. Inline math travels as a single object.
- Repeat `--font-bold` and `--font-italic` to specify ordered style fallbacks. Choose matching static faces. Variable fonts use weights 400 and 700 and italic or slant axes where available. Missing style glyphs fall back to synthetic styling of the regular face. Documents with dedicated style fonts use TYPS v12.

## Chinese papers and Unicode fonts

Use `@article zh-CN` in [Markdown](examples/chinese.md) for Chinese metadata labels, theorem names, captions and cross-references. The [Sass example](examples/chinese.scss) sets heading `color`, first-line `text-indent` (0–100pt) and an optional `@page` binding `gutter` on the left of odd pages and right of even pages. Adjacent Chinese source lines join without an extra space. Wrapping accounts for opening and closing punctuation, short final lines and spacing between Chinese and Latin text.

```sh
typiset build examples/chinese.md chinese.typs --style examples/chinese.scss --font fonts/NotoSerifSC.ttf
typiset export chinese.typs paper.pdf --target 595x842 --format pdf
typiset export chinese.typs phone.pdf --target 280x540 --format pdf
```

Run these commands from the Windows bundle root. Source builds can substitute a local [Noto Serif SC](https://github.com/google/fonts/tree/main/ofl/notoserifsc) path. Repeat `--font` for ordered per-character fallback. Without explicit fonts, the CLI checks `TYPISET_FONT`, then `fonts/NotoSerifSC.ttf` beside the executable, then common system fonts for Chinese input. Configure CMake with `-DTYPISET_TEST_FONT=/path/to/NotoSerifSC.ttf` to enable Chinese integration tests.

HarfBuzz 10.4.0 subsets glyphs at compile time. TYPS v11 stores fonts and advances so the standalone reader can reflow and emit PDF with ToUnicode maps without installed source fonts. Supply TrueType or OpenType CFF outlines licensed for embedding and subsetting. Collections use the first face. Math remains vector paths.

## Try one paper at two sizes

From the repository root, use CMake 3.28+ and a C/C++ toolchain with C++20 support. No Node.js, npm or system TeX installation is required. The first configure downloads pinned, SHA-256-verified source archives for [native dependencies](cmake/Dependencies.cmake), [QuickJS-NG](https://github.com/quickjs-ng/quickjs) and [ZeroErr](https://github.com/sunxfancy/zeroerr). Set `-DBUILD_TESTING=OFF` to omit tests and ZeroErr.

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

Full PDF exports report paragraph warnings on stderr with page numbers and coordinates. An `orphan` leaves a first line alone at the bottom of a page or column. A `widow` leaves a last line alone at the top. A `runt` ends a multiline paragraph with at most two English words or three Chinese characters. Warnings do not block export. Indexed `--page` exports skip these checks.

Use the following paragraph style to try alternative line breaks before issuing a warning. `text-wrap: pretty` avoids short tails by word or character count. `min-last-line` alone uses the final line’s natural width as a percentage of the available measure (0%–100%). With both properties, both conditions apply. Single-line paragraphs are exempt. If no suitable break is found, export continues with a single `runt` warning for that tail.

```css
p {
    orphans: 2;
    widows: 2;
    text-wrap: pretty;
    min-last-line: 20%;
}
```

The [sample paper](examples/paper.md) starts with `@page 595 842 42 2 10`. The five integers specify width, height, uniform margin, column count and body size. Lengths use points (72 per inch). A 16 pt gutter separates columns.

| Target | Rule | Result for the sample |
| --- | --- | --- |
| 595 × 842 pt | Exact match, 42 pt margins, 10 pt body | One page, two columns |
| 320 × 600 pt | Fallback, 26 pt margins, 12 pt body | Two pages, one column |

Both dimensions must match. A 595 × 841 target uses the fallback unless it has its own profile. Fallback margins are the smallest of 36 pt, width/12 and height/12, rounded down. Duplicate profiles are errors. The output format is independent of page dimensions. PDF is the first backend.

## Parametric styles with Sass

LibSass runs in process. A compatibility layer accepts one leading local `@use` for an adjacent `_name.scss` or `_name.sass`, numeric or pt overrides and qualified mixin calls. Full Dart Sass module semantics are unsupported.

```sh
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

LibSass evaluates variables, calculations, functions and mixins. Page rules require complete `@page` blocks with the four fields above. Use whole points and an integer column count. Names are optional labels. Width and height select a profile. Stylesheet rules replace matching Markdown profiles in full. Duplicate dimensions within one source or unsupported declarations fail the build. Media queries are unsupported.

Only resolved numbers enter the existing TYPS profile table. Reading and exporting need neither Node.js nor source styles.

## Research notation

```md
@import align
@import units
@import chemistry

@align #motion Motion
  #speed v(t) = v_0 + at
  #position x(t) &= x_0 + v_0 t + at^2/2

Integrate [#speed] to obtain [#position].

@proof By differentiation
  Differentiate the position with respect to time.

@algorithm #scan Scan
  for item in items
    #visit inspect(item)

See [#visit].

@measure 12.340(15) V
@measure 1.234(5)e-3 A
@reaction Cu^2+(aq) + 2e^- ->[cathode] Cu(s)
```

```sh
typiset build examples/align.md align.typs
typiset export align.typs align.pdf --target 280x540 --format pdf
```

[Equations](examples/align.md) · [Proofs](examples/proofs.md) · [Pseudocode](examples/steps.md) · [Measurements](examples/measurements.md) · [Ions](examples/ions.md)

- Put one bare math expression on each line of @align. The first top-level = sets the common axis unless one explicit & is present. Rows are numbered across groups independently of legacy display labels. Use #id before a row to link it. On narrow targets the right side can break at math boundaries. The number stays on the last fragment. Aligned blocks use TYPS v10 and need the new reader.
- Proofs support titles, paragraphs and separate display equations. A hollow square is appended to the last paragraph or display unless it already has an ending mark. Theorem, lemma, proposition and corollary share section numbering by default.
- Prefix an executable algorithm step with #id. Reference it with [#id]. Nested rows have guides. Comments and inputs do not consume numbers, and page breaks do not restart them.
- @measure accepts last-digit uncertainty, two parenthetical terms, or explicit +/- with existing units. 12.340(15) V denotes 12.340 ± 0.015 V, and 1.2(3)(4) V prints both uncertainty terms. The exponent after a parenthetical value applies to the entire measurement. Display precision is preserved. Numeric @table columns with a decimal point align automatically when there is enough room. Mixed columns retain the previous alignment.
- Charge notation follows the formula before its physical state. Use ^+, ^2-, or e^- and optionally a short ASCII condition in brackets after -> or <->. Isotopes precede the element, as in ^14C or ^227_90Th. Hydrates use * or ., as in CuSO4*5H2O. The compiler checks atoms and total charge. It does not infer coefficients or assess reaction feasibility.

## Figures, panels and long tables

```md
@import figures
@import tables

@figure #peak Center
  profile.png | crop=210,0,420,248 | width=70% | caption=top

@panels #profiles Two views
  profile.png | #left Rising edge | crop=0,0,420,248
  profile.png | #right Falling edge | crop=420,0,420,248

Compare [#left] and [#right].

@table #runs Run time
  widths: 80, *, 2*
  Worker | Batch | Time (ms)
  A      | 8     | 4.2
  ^      | 16    | 7.1
  ---
  B      | 8     | 3.9
```

```sh
typiset build examples/figures.md figures.typs
typiset export figures.typs figures.pdf --target 280x540 --format pdf
typiset build examples/grid.md grid.typs
typiset export grid.typs grid.pdf --target 595x842 --format pdf
```

[Figures](examples/figures.md) · [Source image](examples/profile.png) · [72-row table](examples/grid.md)

- Figure and panel image paths are relative to the manuscript. JPEG and PNG are decoded during compilation. Crop coordinates are x, y, width, height in pixels from the top left. Only cropped RGB pixels are stored. The source must fit the 8 MiB decoded RGB budget before cropping. Width is 1–100% of the available slot, limited by height and preserving aspect ratio. Captions default to bottom. Use top or bottom per image.
- Group 2–4 panels. Each needs a unique ID and caption. The group and panels have independent PDF destinations. A panel slot needs about 15 body em for side-by-side layout. Narrow columns stack rows, which can break across pages. Each image stays with its own caption. Figures stay in manuscript order.
- The optional widths line uses integer points and relative weights. After fixed widths, * and 2* split the remainder 1:2. A standalone --- draws a divider. A cell containing only ^ continues the data cell above and excludes that column from the divider. The continuation is expanded for chart data. A merged group must fit with its header. The tables package repeats headers and adds (continued) at column and page breaks. Plain Markdown tables retain the original layout.
- Package figures and tables with explicit widths, separators or merged cells use TYPS v9. The new reader retains support for earlier TYPS versions.

## Linked references and bibliography

```sh
typiset build examples/linked.md linked.typs --bib examples/references.bib --style examples/linked.scss
typiset export linked.typs linked.pdf --target 595x842 --format pdf
```

```md
@article
@cite-style author-year
# Notes
## Introduction {#intro}
[+@knuth1984] discusses literate programming. See [#a, #b, #c].

@theorem #a
  First claim.
@theorem #b
  Second claim.
@theorem #c
  Third claim.

Return to [#intro] or consult [@knuth1984].
```

[Combined example](examples/linked.md) · [Grouped references](examples/refs.md) · [BibTeX data](examples/references.bib)

- Section IDs and package anchors produce internal PDF destinations. TYPS v8 preserves link ranges and targets. Each visual line of a wrapped reference gets its own link rectangle after reflow. Older TYPS files remain readable. Use the matching reader for v8.
- Grouped references deduplicate keys and sort numbers within each type. Three or more consecutive numbers under one prefix form a range. Both displayed endpoints are linked. Labels and joining words use English conventions.
- In article mode repeat `--bib` for additional files. Import supports UTF-8 article, book, inproceedings, misc, software, dataset, online, techreport and unpublished records. Supply title, author (or organization) and a four-digit year (or ISO date). See [software and data](examples/CONFERENCE.md#bibtex-artifacts). Only cited entries appear, in order of first use. Use unique ASCII keys of 1–92 letters, digits or characters from _ . : - . Reserve the bib: prefix for generated links. Colliding author-year labels receive a, b, … in first-citation order. TeX macros are not expanded.
- Numeric citations are the default. For author-year prose, place `@cite-style author-year` immediately after `@article`. Use `[@key]` for (Knuth, 1984) and `[+@key]` for Knuth (1984). The author-year style requires structured bibliography records. Inline styles such as `ref[target="knuth1984"]` remain available.

## Engineering diagrams and code

```md
@import circuit
@import sequence
@import gantt
@import plot
@import listings

@circuit RC
  Vin -- R1 10k -- Vout
  Vout -- C1 100nF -- GND

@sequence Read
  Client -> API: request
  API --> Client: result

@timing Signals
  CLK: 0101 0101
  EN:  0011 1100

@gantt Plan
  start 2026-05-04
  Design: 2d
  Board: 5d
  Firmware: 4d after Design
  Test: 3d after Board, Firmware

@plot Response
  x: -pi..pi
  y: -1..1
  sin(x)
  cos(x)

:::code Literal text
  print("<node>$1</node>")
:::
```

```sh
typiset build examples/engineering.md engineering.typs --style examples/engineering.scss
typiset export engineering.typs engineering.pdf --target 595x842 --format pdf
```

[Engineering example](examples/engineering.md) · [Literal code example](examples/listings.md)

- Circuit accepts a horizontal chain of named nodes separated by R, C or L components with a value. Add shunts from named nodes to GND. At most five positions. Labels are descriptive, with no simulation.
- Sequence uses -> for calls and --> for replies, with 2–5 participants and up to 14 messages. Timing supports up to 14 equal-length binary signals of 1–16 slots each. Spaces group bits.
- Gantt accepts up to 14 tasks over 3660 calendar days. Without start, labels count from D1. Each task follows the previous one by default. Use after with earlier names separated by commas, or at YYYY-MM-DD with a project start. Bars end at the exclusive boundary. Calendar ticks show month and day.
- Plot accepts one or two expressions, or a single line such as `@plot sin(x)`. The default x range is −5 to 5 and y is fitted. Use explicit multiplication, ^, parentheses, pi, e, sin, cos, tan, sqrt, abs, exp, log (natural) and log10. Fixed sampling (192 intervals) can miss narrow features or discontinuities. Use explicit bounds for poles.
- Listings use TYPS v7 for literal numbered monospace lines. Tabs expand to four spaces. A standalone ::: ends the block. No syntax highlighting. Other new drawings reuse v6.

## Algorithms, tables, charts and flowcharts

```md
@import algorithms
@import tables
@import charts
@import flow

@algorithm #best Select
  in: runs
  for run in runs
    if run.time <= 15
      keep(run)

@table #runs Results
  Batch | Time (ms) | Items/s
  8     | 5         | 1600
  16    | 8         | 2000
  32    | 12        | 2667

@bars Throughput
  from #runs: Batch -> Items/s

@line Latency
  from #runs: Batch -> Time (ms)

@flow Screening
  Measure -> In budget?
  In budget? -> Yes: Keep -> Done
  In budget? -> No: Skip -> Done
```

```sh
typiset build examples/methods.md methods.typs --style examples/methods.scss
typiset export methods.typs methods.pdf --target 595x842 --format pdf
```

[Methods paper](examples/methods.md) · [Stylesheet](examples/methods.scss)

- **algorithms** is enabled by default. Indent two spaces per level, up to eight levels. Input and output fields are optional. Lines beginning with // become unnumbered comments. Older bullet syntax remains valid. Pseudocode is typeset without execution.
- **tables** reads a header and rows separated by pipes, tabs or simple commas without CSV quoting. Use 2–16 columns. Text after the first column is right aligned for simple cells. Rows stay together across page breaks. Headers repeat on continuation pages. Inline math is supported. Thead and body selectors are `table > thead` and `table > tr` (font size).
- **charts** takes one series of category/value pairs, one per line such as `Small: 12`, or two named columns from a preceding table in the same document. Column names must match exactly. Categories are equally spaced in source order. Use up to 12 points, at least two for lines. Signed values are allowed. Axes include zero. Bars and lines share a counter.
- **flow** reads directed paths. Identical names merge. A trailing question mark makes a decision diamond. Write a branch label before a colon after the arrow. Supports acyclic graphs up to 10 levels, 4 nodes per level and 48 edges. Edges must connect adjacent levels. Keep labels short. Dense graphs may have crossings.
- **Reader** uses TYPS v6 for package tables and drawings, keeping older files readable. A drawing is one unbreakable box. Charts and diagrams contain vector paths and selectable text. Too-long labels can fail on narrow targets. Custom parsers can return `node.row(cells, header)` and `node.drawing(width, height, primitives)`. See [charts.mjs](packages/charts.mjs) and [flow.mjs](packages/flow.mjs) for drawing examples.

## Importing domain languages

[Lab report](examples/lab.md) · [Styles](examples/lab.scss) · [Whole-file example](examples/series.md)

Put imports before all other content, including `@article`. An unaliased import enables both qualified names and unique short names. An alias exposes qualified commands only. Imports apply to one compilation. Duplicate modules and namespace collisions are errors. The compiler registers package names up front and loads a package when the document imports it. The academic and algorithms packages remain available by default.

```md
@import chemistry as chem
@import units
@import statistics

@chem.reaction 2H2 + O2 -> 2H2O

@convert 72 km/h -> m/s

@summary #sample Readings
  18, 20, 19
  21, 22

:::summary #repeat Second run
21 20 18
20 19
:::
```

```sh
typiset build examples/lab.md lab.typs --style examples/lab.scss
typiset export lab.typs lab.pdf --target 595x842 --format pdf
typiset build examples/series.md series.typs
```

The host owns boundaries. A parser receives one invocation. The form field is independent of counter scope.

| form | Input |
|---|---|
| line | The argument after the command is title. No body. |
| indent | An immediately following line indented by two spaces or a tab starts the body. One level is removed. Blank lines inside are allowed. Dedenting ends the block. |
| fence | Open with `:::command` at column one. A separate `:::` at column one ends the body. No nesting or dedenting. |
| document | Put `@document summary` immediately after imports to consume the remaining file. Requires the command to declare `document: true`. |

Bodies are passed as text without recursive command expansion. Output nodes still participate in styles and references. A paragraph in ordinary prose never selects a parser implicitly.

- [chemistry](packages/chemistry.mjs) checks conservation of atoms in neutral formulas with integer coefficients, groups and optional (s), (l), (g), (aq). Use -> or <->. See Research notation for ion syntax. No automatic balancing.
- [units](packages/units.mjs) converts products and quotients of supported units, evaluated left to right. Use m3 or m^3. Prefixes are G, M, k, c, m, u and n. No offset units. Output uses up to 12 significant digits.
- [statistics](packages/statistics.mjs) accepts 2–100000 comma or whitespace separated numbers. Reports mean, sample standard deviation (n−1), median and range to six significant digits. Each reaction or conversion occupies one line in a block.

To add a language, save the following trusted ES module as notes.mjs and supply `--package notes.mjs`. The document can then use `@import notes` followed by `@note Hello`. The package name comes from the file name. Imports resolve registered names only. They never fetch files or execute a path specified in Markdown. `--package` records the name; the module runs after `@import`. A package may also export a `styles` object of callbacks. Document strings come from [i18n.mjs](packages/i18n.mjs); a custom package can `import {heading, t} from 'typiset:/packages/i18n.mjs'` and read `locale` from the parser input. `--script` files remain classic scripts and can still call `typiset.package` to register commands eagerly.

```js
export default {
  note: {
    document: true,
    parse({form, title, body}, node) {
      const text = form === 'line' ? title : body;
      return text.trim().split(/\r?\n/).filter(s => s.trim()).map(s => node.text(s.trim()));
    }
  }
};
```

## Document elements and academic packages

Markdown, embedded XML elements and package output share a build-time element tree rooted at `document`. Use TeX syntax inside math. Use native commands elsewhere. [Manuscript](examples/domains.md) · [SCSS](examples/domains.scss) · [Parser and style callback](examples/stats.mjs)

```md
## Method {#method}
See [#bound].

@theorem #bound Mean bound
  The mean is at most $M$.

Second paragraph.

<note class="practical" ref="units">
Use milliseconds.
</note>
```

```scss
section:nth-of-type(1) > p:nth-of-type(2) { font-style: italic; }
#method > h2 { font-size: 16pt; }
theorem[ref="bound"] > heading { font-size: 14pt; }
ref[target="bound"] { font-weight: bold; }
note.practical { typiset-js: callout; }
```

```sh
typiset build examples/domains.md domains.typs --package examples/stats.mjs --style examples/domains.scss
typiset export domains.typs domains.pdf --target 595x842 --format pdf
```

A single # creates h1. Two hashes start a section containing h2. Deeper headings start nested subsection elements. Blank lines separate paragraphs. The selector above counts direct paragraphs only, skipping headings and environments. Use nth-child to count all element siblings. Both accept positive integers, odd and even. Select by tag, class, ID, attribute presence or equality, child or descendant, with comma lists. Rules apply by specificity then source order. Face, size and left inset propagate to descendants.

- Select a target with `#bound` or `theorem[ref="bound"]`. Select mentions with `ref[target="bound"]` for `[#bound]` and `<ref target="bound"/>`. For `[@paper]`, use `ref[target="paper"]` for the citation and `reference[ref="paper"]` for its bibliography entry.
- XML subset only. Place container tags on separate lines with quoted attributes. A single-line element occupying a whole line is a block. Simple paired tags inside prose support one inline level. Block text accepts integer font-size (6–72pt) and margin-left (0–256pt, capped at one third of the column). Inline and block text support font-weight (normal/bold) and font-style (normal/italic), one face at a time. Tables and images retain dedicated layout. No full XML parser, browser CSS or general LaTeX import.
- A package `styles` export, or `typiset.style('callout', fn)` in a script, registers a synchronous callback receiving tag, attrs, index, ordinal and text. Return a property object. Package styles register when the document imports that package. Only load trusted packages and styles. A style names a callback and cannot inject JS source.
- Built-ins include theorem, lemma, proposition, corollary, definition, example, assumption, proof, remark and algorithm. The first four share a section counter. Put `@set theorem label=Result scope=document` before commands. Other options include counter (name or false) and style (text or emphasis). Indent the body by two spaces. Algorithm lines accept in/out fields and indented pseudocode.
- Repeat `--package` to load `.mjs` parser modules. The default export is the command table, as in `export default {sample: {parse(input, node) { return [node.text(input.body)] }}}`. Input contains title, body, line, config, number, reference and anchor. Return a nonempty array of text, heading, emphasis, step or equation nodes synchronously. Import the package, then use `@stats.sample` or the unambiguous short name. `--script` may call `typiset.configure` and must yield Markdown.
- TYPS v5 extends v4 after each block text with command, anchor, node kind, indent, size, face, inset and inline face ranges. Documents without components or element styles retain earlier formats. No JS or selector matching runs in the reader.

## Journal articles

```sh
typiset build examples/article.md article.typs
typiset export article.typs article.pdf --target 595x842 --format pdf
typiset export article.typs mobile.pdf --target 320x600 --format pdf
```

Start with `@article` on the first nonblank line. See the [complete source](examples/article.md). After the single `#` title, optional one-line fields `@author`, `@affiliation`, `@abstract` and `@keywords` span all columns. Use `##` for numbered sections and `###` for subsections. Do not skip levels. Cite with `[@key]` and supply one `@ref key Bibliography text` line per work. Entries are numbered in first-use order. Missing citations and duplicate definitions are errors.

Article mode measures proportional Times faces, limits word spacing during justification, prefers to keep headings with text, avoids isolated lines when space permits, balances the last columns and adds page numbers. A text-only article writes TYPS v2 with a role integer after each block level. Ordinary sources still emit v1. New readers accept both versions. The sample uses printable ASCII and manually formatted bibliography entries.

## TeX math and JavaScript

[Markdown sample](examples/math.md) · [QuickJS example](examples/math.js) · [C++ API](include/typiset/typiset.hpp)

The C++ compiler uses MicroTeX and stb_truetype with embedded fonts. Command coverage and glyph metrics can differ from MathJax.

```sh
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

```cpp
#include <typiset/typiset.hpp>
auto result = typiset::render_math(R"(\sqrt{x^2+1})", true);
auto svg = result.svg;
auto width = result.formula.width / 1000.0;
```

Write inline math with `$...$` or `\(...\)`. Start a separate line with `$$` or `\[` and close with `$$` or `\]` for display math. A display may span multiple lines. Add `\label{key}` inside to number it. Use `\eqref{key}` in prose, including before the definition. Unlabelled displays are unnumbered.

QuickJS helpers return Markdown fragments. The synchronous `typiset.math.render()` calls the C++ API below. It returns SVG, vector paths, width, ascent and descent. JavaScript uses em units and C++ uses thousandths of an em. Identical formulas are cached per document.

The [vendored MicroTeX core](third_party/microtex/README.md) measures TeX at compile time. It marks top-level relations and binary operators after unary signs have been classified. The document carries these positions with complete outline boundaries. On narrow screens the reader chooses breaks, places the equation number once on the last line and scales only groups too wide to fit. Inline expressions, fractions and matrices stay intact. PDF math is vector artwork and is omitted by text extractors. Full LaTeX documents and arbitrary packages are outside the supported subset.

## Reflowing equations, tables and figures

```sh
typiset build examples/flow.md flow.typs
typiset export flow.typs print.pdf --target 595x842 --format pdf
typiset export flow.typs phone.pdf --target 280x540 --format pdf
```

[The example](examples/flow.md) contains a polynomial, an embedded plot and a table with math in its header. Compare one equation line at 595 pt with two at 280 pt. The same file works after the original PNG has been removed.

- Pipe tables require outer pipes, a separator row of at least three dashes per cell and 2–16 columns. Rows can wrap internally. Each row must fit on one page. Merged cells and literal pipes inside cells are unsupported.
- Write `![Caption](profile.png)` on a separate line. PNG and JPEG paths must remain under the Markdown directory. In C++, pass the asset directory as the fourth argument of `compile`. Images flatten onto white, keep their aspect ratio and stay with the numbered caption. The uncompressed RGB budget is 8 MiB per document. The complete file limit is 16 MiB.
- [The layout primitives](src/boxes.hpp) measure atoms and adjustable spaces in thousandths of a point. Horizontal boxes pack text or math groups. Vertical boxes paginate rows, including compound rows for tables and figures. The v1 Courier path preserves its fixed-width breaking rules.

### Standalone reader

```sh
cmake -S . -B build-reader -DTYPISET_READER_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-reader --config Release --parallel 4
```

This builds `typiset_engine` and an export-only CLI with HarfBuzz and SheenBidi fetched at configure time for offline use. Only the full compiler builds the [vendored MicroTeX sources](third_party/microtex/README.md) for math. The reader does not parse TeX or execute scripts. The full compiler still fetches the other pinned dependencies on first configuration.

## Architecture

### 1. Parse and compile · `typiset_compiler`

[The compiler](src/compiler.cpp) loads a Markdown file into memory. An optional [build script](examples/build.js) sees the global string `markdown` and must evaluate to a string. Only run trusted scripts. QuickJS-NG is linked on the compiler side. The compiler parses headings and paragraphs, joins soft line breaks, validates page geometry and serializes the result. No script or bytecode enters the package.

[The codec](src/format.cpp) writes the four bytes `TYPS`, a version field, a counted profile table, then a counted sequence of blocks. Each profile contains the five directive fields. Each block stores heading level (0 for paragraphs), byte length and text. Integers are unsigned 32-bit little-endian. The decoder rejects unknown versions, invalid counts, truncated data and trailing bytes.

### 2. Resolve, lay out and render · `typiset_engine`

[Layout](src/layout.cpp) resolves the profile, wraps text, fills columns in reading order and returns positioned lines in page coordinates. [The PDF backend](src/pdf.cpp) consumes those lines. Reader applications can link the engine alone, decode once and reuse the same document across viewport changes. The [public API](include/typiset/typiset.hpp) also supports direct export.

```cpp
#include <typiset/typiset.hpp>

auto render(const std::string& bytes, typiset::Target target) {
    auto document = typiset::decode(bytes);
    return typiset::pdf(typiset::layout(document, target));
}
```

Versions 1–3 cover plain text, articles and math outlines respectively. Breakable formulas, tables or figures select v4. Version 4 adds an article flag after the version and a role for every block. A figure adds dimensions and RGB bytes. Each formula ends with a counted list of horizontal offsets, path byte offsets and break penalties. Older files remain readable. Older readers cannot open v4.

## Fidelity and performance

The authoring preview and export should share the same layout function. [Tests](tests/pipeline.cpp) check profile selection, column changes, byte-identical repeat PDF export in one build, script removal and malformed inputs. An exact profile fixes geometry. Reproducing a publication across engine versions and platforms will also require embedded fonts, versioned shaping rules and reference layout tests.

The current implementation performs a full layout per call. Real-time resizing is a design goal. The next steps are to cache measured paragraphs, invalidate affected pages and benchmark resize latency on long papers before claiming an interactive frame rate.

## Scope

- **Today** — Single-file [TyPiSet Markdown](docs/MARKDOWN.md): host headings, paragraphs, math, tables, figures and XML, plus JS package commands. UTF-8, embedded TrueType subsets, Courier and Times, 1–4 columns, 120–20,000 pt page dimensions. Long words split at character boundaries. CommonMark emphasis, lists and links stay literal.
- **Next** — Multi-file projects, compressed resources, color fonts and broader viewer testing.
- **Publication workflow** — Floating figures and configurable pagination, an interactive reader and HTML/EPUB backends.

## Licensing

Original project code and documentation are licensed under [MPL-2.0](LICENSE). See the [source notice](NOTICE). Commercial use and integration into proprietary applications are welcome. When distributing executables, make the corresponding MPL-covered source, including modifications, available to recipients and explain how to obtain it. Separate files containing no MPL-covered code may use other terms.

Original [examples and templates](examples/LICENSE) use MIT. Keep the MIT notice when redistributing copies or substantial portions. The starter command includes `LICENSE.template`. Writing a paper with TyPiSet does not impose a license on your original work or require a logo. Check separate permissions for fonts and other assets.

See [brand policy](TRADEMARKS.md) and [third-party notices](THIRD_PARTY_NOTICES.md).
