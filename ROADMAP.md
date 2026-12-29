# TyPiSet package roadmap

[中文版](ROADMAP.zh-CN.md) · [Examples](examples/engineering.md)

The reference links lead to CTAN. The order reflects reuse in papers and implementation dependencies, not a download ranking. Preserve TeX math syntax within the supported subset. Other features use TyPiSet DSLs and Sass. Names in planned rows are proposals.

**Next milestone** · A link from a wrapped reference to a later figure must reach the same target after reflow. Preserve destination IDs and reference ranges through TYPS and resolve page coordinates in the reader. Reuse this for grouped references and citations.

Each row is one work item. Ship a minimal manuscript, negative parser cases, round-trip tests, both paper and narrow PDFs, reader equality and synchronized documentation. Verify Windows, macOS and Linux separately before marking portability complete. Keep old TYPS inputs readable. JS only runs at build time.

## 1 · Delivered subsets and follow-up work

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 1 | [circuitikz](https://ctan.org/pkg/circuitikz) | circuit | RLC rail and grounded branches | Verify polarity and junctions for sources and diodes |
| 2 | [pgf-umlsd](https://ctan.org/pkg/pgf-umlsd) | sequence | Requests and dashed replies | Self calls, activation bars and nested calls |
| 3 | [tikz-timing](https://ctan.org/pkg/tikz-timing) | timing | Aligned binary traces | Check transitions through X and Z states |
| 4 | [pgfgantt](https://ctan.org/pkg/pgfgantt) | gantt | Dates, durations, joins | Milestones, dependency arrows and year boundaries |
| 5 | [pgfplots](https://ctan.org/pkg/pgfplots) | plot / charts | Single-series data and two functions | Scatter, log axes, legends and discontinuities |
| 6 | [listings](https://ctan.org/pkg/listings) | listings | Literal text, numbers and wrapping | Line ranges, highlighting and continued lines |

## 2 · Navigation and bibliography

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 7 | [hyperref](https://ctan.org/pkg/hyperref) | links | Reference text only | Follow cross-page PDF links on both targets |
| 8 | [cleveref](https://ctan.org/pkg/cleveref) | refs | Single named references | Group by type and compress consecutive numbers |
| 9 | [biblatex](https://ctan.org/pkg/biblatex) | bibliography | Manual entries only | Read article, book and proceedings entries and flag duplicate keys |
| 10 | [natbib](https://ctan.org/pkg/natbib) | citations | Numeric citations | Switch numeric and author-year styles, including textual citations |

## 3 · Figures and tables

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 11 | [graphicx](https://ctan.org/pkg/graphicx) | figures | Raster images | Crop, bound width, preserve aspect and flag missing files |
| 12 | [caption](https://ctan.org/pkg/caption) | captions | Basic captions | Shared counters and positioning, keep captions attached |
| 13 | [subcaption](https://ctan.org/pkg/subcaption) | panels | Planned | Two panels stack on narrow pages with stable subreferences |
| 14 | [booktabs](https://ctan.org/pkg/booktabs) | tables | Three horizontal rules | Partial group rules and header spacing |
| 15 | [tabularx](https://ctan.org/pkg/tabularx) | tables | Equal-width columns | Mix fixed and flexible columns without overflow |
| 16 | [longtable](https://ctan.org/pkg/longtable) | tables | Page breaks between rows | Repeat headers and continuation markers across three pages |
| 17 | [multirow](https://ctan.org/pkg/multirow) | tables | Planned | Keep row spans together and reject overlapping cells |

## 4 · Research notation

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 18 | [amsmath](https://ctan.org/pkg/amsmath) | math | Native math subset | Align multiline equations, number rows and reflow |
| 19 | [amsthm](https://ctan.org/pkg/amsthm) | academic | Theorems, proofs and counters | Proof endings and shared counter resets |
| 20 | [algorithm2e](https://ctan.org/pkg/algorithm2e) | algorithms | Indented pseudocode | Branch guides, line references and page continuations |
| 21 | [siunitx](https://ctan.org/pkg/siunitx) | units | Dimension conversion | Uncertainty, scientific notation and decimal alignment |
| 22 | [mhchem](https://ctan.org/pkg/mhchem) | chemistry | Neutral equation checks | Ions, charge balance and arrow annotations |

## 5 · Page and typography foundations

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 23 | [geometry](https://ctan.org/pkg/geometry) | page | Target profiles | Mirrored margins and binding offset |
| 24 | [xcolor](https://ctan.org/pkg/xcolor) | paint | Fixed drawing colors | Named Sass colors shared by text and vectors |
| 25 | [babel](https://ctan.org/pkg/babel) | language | Planned | Add Unicode shaping before multilingual breaks and captions |
| 26 | [microtype](https://ctan.org/pkg/microtype) | typography | Basic advances and spacing | Reproducible punctuation protrusion and expansion samples |
