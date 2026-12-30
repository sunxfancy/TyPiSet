# TyPiSet package roadmap

[中文版](ROADMAP.zh-CN.md) · [Examples](../examples/engineering.md) · [Markdown](MARKDOWN.md) · [Document format](FORMAT.md)

The reference links lead to CTAN. The order reflects reuse in papers and implementation dependencies, not a download ranking. Preserve TeX math syntax within the supported subset. Other features use TyPiSet DSLs and Sass. Names in planned rows are proposals.

[Phase 6 multilingual sample](../examples/scripts.md)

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
| 7 | [hyperref](https://ctan.org/pkg/hyperref) | links | Internal PDF jumps after reflow | Bookmarks and external links |
| 8 | [cleveref](https://ctan.org/pkg/cleveref) | refs | Grouped and compressed ranges | Localized labels and conjunctions |
| 9 | [biblatex](https://ctan.org/pkg/biblatex) | bibliography | Three BibTeX entry types | More entry types and sorting |
| 10 | [natbib](https://ctan.org/pkg/natbib) | citations | Numeric, author-year and narrative citations | Disambiguate same author and year |

## 3 · Figures and tables

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 11 | [graphicx](https://ctan.org/pkg/graphicx) | figures | Crop and proportional sizing | Rotation and vector imports |
| 12 | [caption](https://ctan.org/pkg/caption) | captions | Top and bottom captions | Caption spacing and localization |
| 13 | [subcaption](https://ctan.org/pkg/subcaption) | panels | Linked responsive panels | Panel-specific sizing policies |
| 14 | [booktabs](https://ctan.org/pkg/booktabs) | tables | Weighted rules and group separators | Rule spacing controls |
| 15 | [tabularx](https://ctan.org/pkg/tabularx) | tables | Fixed and weighted columns | Content-driven minimum sizes |
| 16 | [longtable](https://ctan.org/pkg/longtable) | tables | Repeated headers at page and column breaks | Custom continuation captions |
| 17 | [multirow](https://ctan.org/pkg/multirow) | tables | Atomic row spans | Horizontal cell spans |

## 4 · Research notation

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 18 | [amsmath](https://ctan.org/pkg/amsmath) | math | Shared axis, numbered lines and wrapping | Multiple axes and shared numbering with display math |
| 19 | [amsthm](https://ctan.org/pkg/amsthm) | academic | Proof endings and section counters | Proof-specific styles and end mark placement |
| 20 | [algorithm2e](https://ctan.org/pkg/algorithm2e) | algorithms | Line links, guides and continued numbering | Block folding and named procedures |
| 21 | [siunitx](https://ctan.org/pkg/siunitx) | units | Uncertainty, exponents and decimal columns | Compound uncertainties and scientific table cells |
| 22 | [mhchem](https://ctan.org/pkg/mhchem) | chemistry | Ions, charge checks and arrow conditions | Isotope notation and hydrate dots |

## 5 · Page and typography foundations

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 23 | [geometry](https://ctan.org/pkg/geometry) | page | Mirrored binding gutter | Multi-page gutter regression |
| 24 | [xcolor](https://ctan.org/pkg/xcolor) | paint | Sass block text color | Vector palettes |
| 25 | [babel](https://ctan.org/pkg/babel) | language | Chinese labels, Unicode subsets and fallback | Complex shaping and bidi |
| 26 | [microtype](https://ctan.org/pkg/microtype) | typography | CJK breaks, optical hanging and mixed spacing | Glyph expansion |

## 6 · Fonts and complex scripts

Implemented style matching, cluster shaping, line-level bidi ordering and PDF logical text mapping.

## 7 · Outlines and text extraction

The [specimen](../examples/outlines.md) exercises CFF1 and grapheme fallback. Tests cover CFF2 variable weights and full-page bidi extraction.
