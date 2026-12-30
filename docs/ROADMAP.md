# TyPiSet package roadmap

[中文版](ROADMAP.zh-CN.md) · [Examples](../examples/engineering.md) · [Markdown](MARKDOWN.md) · [Document format](FORMAT.md)

The reference links lead to CTAN. The order reflects reuse in papers and implementation dependencies, not a download ranking. Preserve TeX math syntax within the supported subset. Other features use TyPiSet DSLs and Sass. Names in planned rows are proposals. Item-by-item coverage and completeness against each user manual are in [LaTeX package coverage and completeness](LATEX_MAP.md).

[Phase 6 multilingual sample](../examples/scripts.md)

Each row is one work item. Ship a minimal manuscript, negative parser cases, round-trip tests, both paper and narrow PDFs, reader equality and synchronized documentation. Verify Windows, macOS and Linux separately before marking portability complete. Keep old TYPS inputs readable. JS only runs at build time.

## 1 · Delivered subsets and follow-up work

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 1 | [circuitikz](https://ctan.org/pkg/circuitikz) | circuit | R, C, L, voltage and current sources, diodes, switches, polarity and junctions | Transistors and logic gates |
| 2 | [pgf-umlsd](https://ctan.org/pkg/pgf-umlsd) | sequence | Requests, replies, self calls, activation bars, nested calls, opt/alt/loop | Delayed messages |
| 3 | [tikz-timing](https://ctan.org/pkg/tikz-timing) | timing | 0/1/X/Z, clocks and labelled data cells | Bus transition marks |
| 4 | [pgfgantt](https://ctan.org/pkg/pgfgantt) | gantt | Dates, durations, joins, milestones, groups and progress | Start-to-start links |
| 5 | [pgfplots](https://ctan.org/pkg/pgfplots) | plot / charts | Functions, scatter, log axes, legends, discontinuities and axis labels | Error bars |
| 6 | [listings](https://ctan.org/pkg/listings) | listings | Literal text, numbers, wrapping, ranges and line highlighting | Language highlighting |

## 2 · Navigation and bibliography

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 7 | [hyperref](https://ctan.org/pkg/hyperref) | links | Internal jumps, allowlisted external links and heading bookmarks | PDF metadata |
| 8 | [cleveref](https://ctan.org/pkg/cleveref) | refs | Grouped ranges, localized conjunctions and sentence case | Page references |
| 9 | [biblatex](https://ctan.org/pkg/biblatex) | bibliography | Common entry types, crossref and sorting | Split bibliographies |
| 10 | [natbib](https://ctan.org/pkg/natbib) | citations | Numeric, author-year, narrative, year suffixes, author-only and year-only | Pre-notes and post-notes |

## 3 · Figures and tables

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 11 | [graphicx](https://ctan.org/pkg/graphicx) | figures | Crop, proportional width and right-angle rotation | Vector imports |
| 12 | [caption](https://ctan.org/pkg/caption) | captions | Top and bottom captions, spacing and localized names | Caption fonts |
| 13 | [subcaption](https://ctan.org/pkg/subcaption) | panels | Linked responsive panels and column weights | Per-panel rotation policy |
| 14 | [booktabs](https://ctan.org/pkg/booktabs) | tables | Weighted rules, group separators and rule spacing | Partial rules |
| 15 | [tabularx](https://ctan.org/pkg/tabularx) | tables | Fixed columns, weighted columns and content minima | Spanning headers |
| 16 | [longtable](https://ctan.org/pkg/longtable) | tables | Repeated headers and continuation captions | Table footers |
| 17 | [multirow](https://ctan.org/pkg/multirow) | tables | Row spans and column spans | Wrapped text inside spans |

## 4 · Research notation

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 18 | [amsmath](https://ctan.org/pkg/amsmath) | math | One axis, numbered rows, shared numbering with display math | Multiple axes |
| 19 | [amsthm](https://ctan.org/pkg/amsthm) | academic | Proof endings, section counters and proof style | Custom theorem styles |
| 20 | [algorithm2e](https://ctan.org/pkg/algorithm2e) | algorithms | Line links, guides, continued numbering and named procedures | Block folding |
| 21 | [siunitx](https://ctan.org/pkg/siunitx) | units | One or two uncertainties, exponents and decimal columns | Angles and uncertainty descriptors |
| 22 | [mhchem](https://ctan.org/pkg/mhchem) | chemistry | Ions, charge checks, arrow conditions, isotopes and hydrates | Bonds and radical dots |

## 5 · Page and typography foundations

| # | CTAN | TyPiSet | Today | Next acceptance test |
|---|---|---|---|---|
| 23 | [geometry](https://ctan.org/pkg/geometry) | page | Page size, margins and a mirrored binding gutter | Mid-document layout changes |
| 24 | [xcolor](https://ctan.org/pkg/xcolor) | paint | Sass text colour | Drawing palettes |
| 25 | [babel](https://ctan.org/pkg/babel) | language | English and Chinese labels, fallback, shaping and bidi | Hyphenation for more languages |
| 26 | [microtype](https://ctan.org/pkg/microtype) | typography | CJK breaks, optical hanging and mixed spacing | Glyph expansion |

## 6 · Fonts and complex scripts

Implemented style matching, cluster shaping, line-level bidi ordering and PDF logical text mapping.

## 7 · Outlines and text extraction

The [specimen](../examples/outlines.md) exercises CFF1 and grapheme fallback. Tests cover CFF2 variable weights and full-page bidi extraction.
