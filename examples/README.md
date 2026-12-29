# TyPiSet examples

[简体中文](README.zh-CN.md) · [Project home](../README.md)

[IEEE and ACM papers, starters and review previews](CONFERENCE.md)

Start at 01 for the basics or 21 for multilingual typography. Use the Markdown filename without its extension as the example name.

## Render the examples

Run from the repository root with CMake 3.28 or newer. Examples 01–20 require no additional fonts. For 21–27 first run `cmake -P tests/fonts.cmake` or pass `-DFONTS=path` pointing to equivalent font files.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
cmake -DONLY=paper -P examples/render.cmake
cmake -P tests/fonts.cmake
cmake -P examples/render.cmake
```

The script looks for typiset in build/Release or build. Override it with `-DCLI=path`. Use `-DOUT=path` to change the default output directory `build-examples/`. Put all options before `-P`. Each example compiles once to TYPS and exports a 595×842 PDF and the narrow target shown below. Generated files stay outside version control.

## First steps

| # | Topic | Source | Companion files | Narrow |
|---|---|---|---|---|
| 01 | Parameterized Sass and a JS title | [paper.md](paper.md) | [paper.scss](paper.scss) · [paper.sass](paper.sass) · [_layout.scss](_layout.scss) · [build.js](build.js) | 320×600 |
| 02 | Two columns to one | [article.md](article.md) | — | 320×600 |
| 03 | Inline math, PNG and tables | [flow.md](flow.md) | [profile.png](profile.png) | 280×540 |


## Mathematics and references

| # | Topic | Source | Companion files | Narrow |
|---|---|---|---|---|
| 04 | TeX math and the JS API | [math.md](math.md) | [math.js](math.js) | 320×600 |
| 05 | Aligned equations | [align.md](align.md) | — | 280×540 |
| 06 | Theorems and proofs | [proofs.md](proofs.md) | — | 280×540 |
| 07 | Grouped cross-references | [refs.md](refs.md) | — | 280×540 |
| 08 | BibTeX citations | [citations.md](citations.md) | [references.bib](references.bib) | 280×540 |
| 09 | Linked paper with author–year citations | [linked.md](linked.md) | [linked.scss](linked.scss) · [references.bib](references.bib) | 280×540 |


## Code, grids and diagrams

| # | Topic | Source | Companion files | Narrow |
|---|---|---|---|---|
| 10 | Search pseudocode | [steps.md](steps.md) | — | 280×540 |
| 11 | Numbered code listings | [listings.md](listings.md) | — | 280×540 |
| 12 | Spanning cells and decimal alignment | [grid.md](grid.md) | — | 280×540 |
| 13 | Figure panels and captions | [figures.md](figures.md) | — | 280×540 |
| 14 | Algorithms, tables, charts and flowcharts | [methods.md](methods.md) | [methods.scss](methods.scss) | 280×540 |
| 15 | Circuits, sequences, Gantt and function plots | [engineering.md](engineering.md) | [engineering.scss](engineering.scss) | 280×540 |


## Science and custom languages

| # | Topic | Source | Companion files | Narrow |
|---|---|---|---|---|
| 16 | Units and uncertainty | [measurements.md](measurements.md) | — | 280×540 |
| 17 | Ions and charge balance | [ions.md](ions.md) | — | 280×540 |
| 18 | Chemistry, units and statistics | [lab.md](lab.md) | [lab.scss](lab.scss) | 280×540 |
| 19 | Document-wide DSL | [series.md](series.md) | — | 280×540 |
| 20 | Custom JavaScript parser | [domains.md](domains.md) | [stats.mjs](stats.mjs) · [domains.scss](domains.scss) | 280×540 |


## Typography and Unicode

| # | Topic | Source | Companion files | Narrow |
|---|---|---|---|---|
| 21 | Chinese typography and binding margins | [chinese.md](chinese.md) | [chinese.scss](chinese.scss) | 280×540 |
| 22 | Variable weights and real italics | [faces.md](faces.md) | [faces.scss](faces.scss) | 300×640 |
| 23 | Whole-cluster fallback | [fallback.md](fallback.md) | — | 300×640 |
| 24 | OpenType CFF1 outlines | [outlines.md](outlines.md) | [outlines.scss](outlines.scss) | 300×640 |
| 25 | Right-to-left text and numbers | [bidi.md](bidi.md) | — | 300×640 |
| 26 | Mixed scripts and full-page extraction | [scripts.md](scripts.md) | [scripts.scss](scripts.scss) | 300×640 |
| 27 | Copy and compare Unicode text | [copy.md](copy.md) | — | 300×640 |

## Typography checks

- Compare weights 400 and 700 with italic in 22. Inspect the marks on e, ẹ and ẹ́ in 23 and the CFF shapes in 24.
- Check parentheses and digits in 25. With PyMuPDF 1.26.7, run the command below to extract every rendered PDF that has a golden file and compare the text character by character. Copy the lines in 27 to check accents, Devanagari conjuncts and Arabic punctuation.

```sh
python tests/pdf_extract.py --from-dir build-examples
```
