# Feature map for common LaTeX packages

[中文版](LATEX_MAP.zh-CN.md) · [Roadmap](ROADMAP.md) · [Markdown](MARKDOWN.md)

The roadmap named the corresponding LaTeX packages, but it did not say which features TyPiSet should take from them. This note reads the current user manuals, compares the commonly used features with the present system, and records the TyPiSet grammar. Math stays inside the supported TeX subset. Other features use TyPiSet DSLs, inline forms and Sass.

The manuals are the current user documents from CTAN or texdoc: circuitikz 1.8.7, pgf-umlsd 0.7, tikz-timing 0.7f, pgfgantt 5.0a, pgfplots 1.18.3, listings 1.11b, hyperref 7.01u, cleveref 0.21.4, biblatex 3.23, natbib 8.31b, the graphicx guide, caption 3.6, subcaption, booktabs 1.61803398, tabularx 2.12a, longtable 4.28, multirow, the amsmath user guide, amsthm 2.20.3, algorithm2e, siunitx 3.6.8, mhchem 4.10, geometry 6.3a, xcolor 3.02, babel 26.17 and microtype 3.2d.

## Selection rules

- Prefer features that papers use repeatedly and that can be stored as stable semantics.
- Leave out features that depend on arbitrary TikZ coordinates, macro expansion or preamble programming.
- Commands use `@command`, fences or short inline forms. A domain package parses the body.
- The reader sees expanded nodes and does not run JavaScript.

## 1. Diagrams and listings

| Package | Common manual features | TyPiSet today | TyPiSet grammar |
|---|---|---|---|
| circuitikz | Resistors, capacitors, inductors, sources, diodes, current sources, switches, nodes, voltage and current labels, transistors, logic gates | R, C, L, voltage sources, diodes, polarity and junctions. This round adds current sources and switches | `@circuit` body: `Vin -- I1 2A -- Vout`. A switch is `S1 open` or `S1 closed`. `reverse` applies to V, I and D |
| pgf-umlsd | Participants, calls, returns, self calls, nested calls, opt/alt/loop fragments, delayed messages | Requests, replies, self calls, activation bars and nested calls. This round adds opt, alt and loop | `opt label`, `alt label`, `else label`, `loop label`, closed by a line `end` |
| tikz-timing | H/L/Z/X, clock C, data cells D{}, buses, repetition, inline nodes | Equal-length 0/1/X/Z traces. This round adds clocks and labelled data cells | `CLK: CCCC` and `DATA: =A0= =A1=`. Clock and data traces use at most 8 slots |
| pgfgantt | Titles, bars, groups, milestones, progress, link types, date formats | Dates, durations, milestones and finish-to-start joins. This round adds groups and progress | `group name` owns the following tasks. `Draft: 3d progress 40` |
| pgfplots | Function plots, scatter, line, bar, log axes, legends, axis labels, error bars, 3D plots | Function plots, scatter, log axes, two-series legends and discontinuities. This round adds axis labels | `@plot` body lines `xlabel: time` and `ylabel: gain` |
| listings | Language highlighting, numbers, ranges, emphasised lines, captions, wrapping, inline code | Literal text, numbers, wrapping, ranges, line highlighting and continued lines. Language highlighting is not included | `:::code [lines=2-8 highlight=4] Title` |

## 2. Navigation and bibliography

| Package | Common manual features | TyPiSet today | TyPiSet grammar |
|---|---|---|---|
| hyperref | Internal jumps, external links, bookmarks, PDF metadata, coloured links, forms | Internal jumps after reflow, allowlisted external links and heading bookmarks | `[#id]`, `[text](#id)`, `[text](https://doi.org/...)` |
| cleveref | Names from the target type, sorted compressed lists, sentence case, page references | Grouped references with sorting and compressed ranges. This round adds sentence case | `[##id]` or `[##a, #b]`. Chinese labels stay unchanged |
| biblatex | Entry types, fields, sorting, styles, citation commands, split bibliographies | Common BibTeX types, crossref, citation or author order | `--bib` and `@ref`. Sass bibliography options control the style |
| natbib | `\citep`, `\citet`, `\citeauthor`, `\citeyear`, notes, same-year disambiguation | Numeric, author-year and narrative citations, plus year suffixes. This round adds author-only and year-only citations | `[@key author]` and `[@key year]` |

## 3. Figures and tables

| Package | Common manual features | TyPiSet today | TyPiSet grammar |
|---|---|---|---|
| graphicx | Width, height, scale, rotation, trim, draft, several image formats | Crop, proportional width and right-angle rotation. PNG and JPEG only | `@figure` options `crop=`, `width=`, `rotate=` |
| caption | Position, skip, font, label separator, localised names | Top or bottom captions, spacing, and English or Chinese names | `caption=top` or `caption=bottom`, Sass `caption-gap` |
| subcaption | Subfigure environments, subcaptions, subfigure references | Two to four linked panels with responsive layout | `@panels` rows `path \| #id caption` |
| booktabs | Top, mid and bottom rules, partial rules, row spacing | Weighted rules and group separators. Sass sets rule spacing | A `---` line inside `@table` |
| tabularx | X columns that share the table width | Fixed columns, weighted flexible columns and content minima | `widths: 80, *, 2*, auto` |
| longtable | Multi-page tables, repeated headers, continuation captions, head and foot | Repeated headers across pages and columns, custom continuation captions | `continued: text` |
| multirow | Row spans and column spans | `^` continues a row span, `>` continues a column span | Cell text `^` or `>` |

## 4. Research notation

| Package | Common manual features | TyPiSet today | TyPiSet grammar |
|---|---|---|---|
| amsmath | equation, align, gather, multline, alignat, cases, matrices, numbering control | Display math and one-axis `@align` share numbering. Document-level multiple axes are not included | One `&` or the first top-level relation on each `@align` row |
| amsthm | Theorem styles, unnumbered variants, proof environment and end mark | Theorem-like commands, proofs and an automatic end mark | `@theorem`, `@proof`, with `@set` for label and counter scope |
| algorithm2e | Algorithms, procedures, functions, branches, loops, line numbers, comments | Indented pseudocode, inputs, outputs and line references. This round adds named procedures and functions | A line `procedure name(args)` or `function name(args)` is unnumbered |
| siunitx | Numbers, units, angles, uncertainties, multiple uncertainties, numeric table columns | Conversion, one uncertainty and decimal alignment. This round adds a second parenthetical uncertainty | `@measure 1.2(3)(4) V` prints both uncertainty terms |
| mhchem | Formulae, charges, states, isotopes, hydrates, arrows and conditions | Ions, charge balance and arrow conditions. This round adds isotopes and hydrates | `^14C`, `^227_90Th`, `CuSO4*5H2O` or `CuSO4.5H2O` |

## 5. Page and text

| Package | Common manual features | TyPiSet today | TyPiSet grammar |
|---|---|---|---|
| geometry | Paper, margins, two-sided binding, header and footer inclusion | Page size, margins, columns and a mirrored binding gutter | `@page`, or Sass `@page` with `gutter` |
| xcolor | Colour models, mixes, named colours, table row colours | Sass text colour. Drawings still use fixed colours | Stylesheet `color` |
| babel | Language selection, localised captions, hyphenation, language switches | Chinese and English labels, font fallback, shaping and bidi | `@article zh-CN` |
| microtype | Protrusion, expansion, tracking, extra kerning | CJK breaks, optical hanging and mixed spacing. Glyph expansion is not included | The layout engine applies these rules. No author command is added |

## Commands added in this round

```md
@circuit
  Vin -- I1 2A -- Vout
  Vout -- S1 closed -- GND

@sequence
  Client => Resolver: fetch
  opt hit
  Resolver -> Cache: get
  end
  return: value

@timing
  CLK:  C C C C
  DATA: =A0= =A1= =ZZ= =FF=

@gantt
  group Review
  Draft: 3d progress 40

@plot
  xlabel: time
  ylabel: gain
  x

@algorithm
  procedure scan(items)
  visit(item)

@reaction ^14CH4 + 2O2 -> ^14CO2 + 2H2O
@reaction CuSO4*5H2O -> CuSO4 + 5H2O
@measure 1.2(3)(4) V

[##method] starts the sentence.
[@knuth1984 author] and [@knuth1984 year]
```

See [nuclides.md](../examples/nuclides.md) and [acquisition.md](../examples/acquisition.md).

## Manual features deferred on purpose

- circuitikz transistors, logic gates and arbitrary paths.
- pgf-umlsd delayed slanted arrows and manual level shifts.
- tikz-timing meta-characters and inline TikZ nodes.
- pgfplots 3D plots, error bars and polar axes.
- listings language highlighting.
- graphicx PDF, EPS and SVG import.
- amsmath alignat with several axes.
- siunitx angles, complex numbers and uncertainty descriptors.
- mhchem bonds, radical dots and precipitation arrows.
- xcolor mix expressions and drawing palettes.
- microtype glyph expansion.

These items stay under review and are outside this round.
