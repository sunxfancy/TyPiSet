# LaTeX package coverage and completeness

[中文版](LATEX_MAP.zh-CN.md) · [Roadmap](ROADMAP.md) · [Markdown](MARKDOWN.md)

This note scores TyPiSet against each package user manual, item by item. The inventory uses the manual's user features and, where the manual is a catalogue, the catalogue entries themselves, such as circuitikz component families and biblatex entry types. Installation notes, implementation code, acknowledgements and driver options outside the author interface are marked not applicable and left out of the ratios.

## Scoring

- **Full**: the manual capability is available through TyPiSet grammar.
- **Partial**: a recognisable subset exists. The note states the gap.
- **Missing**: there is no corresponding capability.
- **N/A**: the item only makes sense inside a LaTeX engine, an external program, or package configuration.

Counted items = full + partial + missing. Coverage = (full + partial) / counted. Completeness = (full + 0.5 × partial) / counted. A partial item adds half to completeness, so coverage can sit well above completeness.

The manuals used here are circuitikz 1.8.7, pgf-umlsd 0.7, tikz-timing 0.7f, pgfgantt 5.0a, pgfplots 1.18.3, listings 1.11b, hyperref 7.01u, cleveref 0.21.4, biblatex 3.23, natbib 8.31b, the graphicx guide, caption 3.6, subcaption 1.6, booktabs, tabularx 2.12a, longtable 4.28, multirow 2.9, the amsmath user guide, amsthm 2.20.3, algorithm2e 5.2, siunitx 3.6.8, mhchem 4.10, geometry 6.3a, xcolor 3.02, babel 26.17 and microtype 3.2d. The comparison uses the current source, including current-source symbols, switches, sequence fragments, clock and data traces, Gantt groups and progress, axis labels, named procedures, isotopes, hydrates, compound uncertainties, sentence references, and author-only or year-only citations.

## Summary

| Package | Counted | Full | Partial | Missing | N/A | Coverage | Completeness |
|---|---:|---:|---:|---:|---:|---:|---:|
| circuitikz | 37 | 1 | 10 | 26 | 0 | 30% | 16% |
| pgf-umlsd | 13 | 5 | 3 | 5 | 0 | 62% | 50% |
| tikz-timing | 22 | 7 | 1 | 14 | 0 | 36% | 34% |
| pgfgantt | 13 | 3 | 5 | 5 | 0 | 62% | 42% |
| pgfplots / charts | 49 | 5 | 13 | 31 | 2 | 37% | 23% |
| listings | 19 | 5 | 4 | 10 | 0 | 47% | 37% |
| hyperref | 11 | 2 | 6 | 3 | 2 | 73% | 45% |
| cleveref | 10 | 4 | 3 | 3 | 0 | 70% | 55% |
| biblatex | 43 | 11 | 10 | 22 | 0 | 49% | 37% |
| natbib | 14 | 5 | 3 | 6 | 0 | 57% | 46% |
| graphicx | 14 | 3 | 3 | 8 | 2 | 43% | 32% |
| caption | 12 | 3 | 5 | 4 | 0 | 67% | 46% |
| subcaption | 9 | 4 | 2 | 3 | 1 | 67% | 56% |
| booktabs | 9 | 7 | 1 | 1 | 0 | 89% | 83% |
| tabularx | 6 | 3 | 1 | 2 | 1 | 67% | 58% |
| longtable | 10 | 7 | 1 | 2 | 1 | 80% | 75% |
| multirow | 8 | 1 | 3 | 4 | 1 | 50% | 31% |
| amsmath | 17 | 3 | 8 | 6 | 0 | 65% | 41% |
| amsthm | 15 | 7 | 7 | 1 | 0 | 93% | 70% |
| algorithm2e | 17 | 6 | 6 | 5 | 0 | 71% | 53% |
| siunitx | 17 | 3 | 5 | 9 | 0 | 47% | 32% |
| mhchem | 16 | 7 | 3 | 6 | 1 | 62% | 53% |
| geometry | 15 | 4 | 5 | 6 | 1 | 60% | 43% |
| xcolor | 13 | 1 | 2 | 10 | 0 | 23% | 15% |
| babel | 11 | 2 | 4 | 5 | 1 | 55% | 36% |
| microtype | 8 | 0 | 2 | 6 | 2 | 25% | 12% |
| **Total** | **428** | **109** | **116** | **203** | **15** | **53%** | **39%** |

Across 26 packages the inventory counts 8 items: 0 full, 2 partial, 6 missing, and 2 not applicable. Coverage is 25%. Completeness is 12%.

A high coverage figure often means one usable path through the manual. Low completeness is concentrated in catalogue features: component families, plot types, bibliography types and typographic controls.

## circuitikz

Manual: CircuiTikZ 1.8.7 user manual, sections 3–5 and component list 4.1–4.26. Counted 37, full 1, partial 10, missing 26, not applicable 0. Coverage 30%, completeness 16%.

| Manual feature | Status | Note |
|---|---|---|
| Path-style components | Partial | Straight rail and grounded shunts only |
| Node-style components | Missing | No standalone node components |
| Component labels | Partial | Labels come from the component text; no voltage or current label syntax |
| Voltage labels | Missing | — |
| Current labels | Missing | — |
| Mirroring and inversion | Partial | reverse applies only to V, I and D |
| Ground symbols | Partial | A three-stroke ground is drawn at each shunt |
| Supply symbols | Missing | — |
| Subcircuits | Missing | — |
| Styles and sizes | Missing | Drawings use fixed stroke width and colour |
| European and American symbols | Partial | Resistors are rectangular; sources use a circled plus and minus |

The catalogue adds 26 counted items, with coverage 23% and completeness 13%. Those items are already included in the package totals above.

| Manual feature | Status | Note |
|---|---|---|
| 4.1 Grounds and supplies | Partial | Grounded shunts only |
| 4.2 Resistive bipoles | Partial | Plain resistor only |
| 4.3 Capacitors and inductors | Full | — |
| 4.4 Diodes | Partial | Plain diode only |
| 4.5 Sources | Partial | Voltage and current sources |
| 4.6 Instruments | Missing | — |
| 4.7 Mechanical analogies | Missing | — |
| 4.8 Miscellaneous bipoles | Missing | — |
| 4.9 Buses | Missing | — |
| 4.10 Crossings | Missing | — |
| 4.11 Arrows | Missing | — |
| 4.12 Terminals | Missing | — |
| 4.13 Connectors | Missing | — |
| 4.14 Block-diagram components | Missing | — |
| 4.15 Transistors | Missing | — |
| 4.16 Tubes | Missing | — |
| 4.17 RF components | Missing | — |
| 4.18 Electromechanical devices | Missing | — |
| 4.19 Transformers | Missing | — |
| 4.20 Amplifiers | Missing | — |
| 4.21 Switches | Partial | Only open/closed two-state switches |
| 4.22 Logic gates | Missing | — |
| 4.23 Flip-flops | Missing | — |
| 4.24 Multiplexers | Missing | — |
| 4.25 Chips | Missing | — |
| 4.26 Seven-segment displays | Missing | — |

## pgf-umlsd

Manual: pgf-umlsd 0.7 manual, sections 1–3. Counted 13, full 5, partial 3, missing 5, not applicable 0. Coverage 62%, completeness 50%.

| Manual feature | Status | Note |
|---|---|---|
| Participants | Partial | Collected from messages, at most 5; thread and instance are not distinguished |
| Participant spacing | Partial | Spaced automatically |
| Style customization | Missing | — |
| Call with return | Full | — |
| Self call | Full | — |
| Message call without return | Full | A -> B |
| Nested calls and activation bars | Full | — |
| Instantaneous message | Full | — |
| Delayed slanted message | Missing | — |
| Interaction fragment | Partial | opt, alt and loop; fragments cannot nest |
| Level adjustment | Missing | — |
| Lifeline bias | Missing | — |
| Timing annotations | Missing | — |

## tikz-timing

Manual: tikz-timing 0.7f manual, sections 2–4. Counted 22, full 7, partial 1, missing 14, not applicable 0. Coverage 36%, completeness 34%.

| Manual feature | Status | Note |
|---|---|---|
| High H | Full | Written as 1 |
| Low L | Full | Written as 0 |
| High impedance Z | Full | — |
| Undefined X | Full | — |
| Data cell D | Partial | Written as =label=; no crossing transitions |
| Unknown data U | Missing | — |
| Toggle T | Missing | — |
| Clock C | Full | — |
| Metastable M | Missing | — |
| Glitch G | Missing | — |
| Space S | Missing | — |
| Half-width lowercase characters | Missing | — |
| Repeat width | Missing | Every slot has the same width |
| Character groups | Missing | — |
| Meta-characters | Missing | — |
| Multi-signal table | Full | — |
| Slot grid | Full | — |
| Inline nodes | Missing | — |
| Clock-arrow library | Missing | — |
| Either-transition library | Missing | — |
| Overlay library | Missing | — |
| Inline timing in text | Missing | — |

## pgfgantt

Manual: pgfgantt 5.0a user guide, sections 2.3–2.9. Counted 13, full 3, partial 5, missing 5, not applicable 0. Coverage 62%, completeness 42%.

| Manual feature | Status | Note |
|---|---|---|
| Time-slot canvas | Partial | Day units, at most 3660 days |
| Date formats | Partial | ISO dates and relative days only |
| Title lines | Partial | Automatic month-day ticks, with a year row across a year boundary |
| Vertical rules | Missing | — |
| Bars | Full | — |
| Groups | Partial | group covers the following tasks; no nested named hierarchy |
| Milestones | Full | — |
| Progress | Partial | A completion fraction from 0 to 100 |
| Label formatting | Missing | — |
| Finish-to-start links | Full | — |
| Other link types | Missing | No start-to-start, finish-to-finish or start-to-finish |
| Custom chart elements | Missing | — |
| Appearance keys | Missing | — |

## pgfplots / charts

Manual: PGFPlots 1.18.3 manual, section 4 reference, excluding dialect notes and internals. Counted 49, full 5, partial 13, missing 31, not applicable 2. Coverage 37%, completeness 23%.

| Manual feature | Status | Note |
|---|---|---|
| Axis environments | Partial | Function plots and data charts are separate commands |
| Coordinate lists | Partial | Scatter accepts numeric coordinates |
| Coordinates from tables | Full | — |
| Mathematical expressions | Partial | Unary functions with a limited operator set |
| Expressions with file data | Missing | — |
| gnuplot | N/A | Depends on an external program |
| External shell programs | N/A | Depends on an external program |
| External graphics as plot sources | Missing | — |
| Coordinates from files | Missing | — |
| Linear plots | Full | — |
| Smooth plots | Missing | — |
| Constant plots | Missing | — |
| Bar plots | Full | — |
| Histograms | Missing | — |
| Box plots | Missing | — |
| Comb plots | Missing | — |
| Quiver plots | Missing | — |
| Stacked plots | Missing | — |
| Area plots | Missing | — |
| Closed filled plots | Missing | — |
| Scatter plots | Full | — |
| 1D mesh plots | Missing | — |
| Interrupted plots | Partial | Function plots break at exclude points and jumps |
| Patch plots | Missing | — |
| Image matrix plots | Missing | — |
| Polar axes | Missing | — |
| Tieline plots | Missing | — |
| Smith charts | Missing | — |
| Three-dimensional plots | Missing | — |
| Markers | Partial | Scatter and line charts use fixed markers |
| Line styles | Partial | The second function curve is dashed |
| Plot colours | Missing | Drawing colours are fixed |
| Colour maps | Missing | — |
| Cycle lists | Missing | — |
| Axis labels | Partial | Function plots accept xlabel and ylabel; data charts have no axis titles |
| Legends | Partial | At most two series |
| Axis line styles | Missing | — |
| Two ordinates | Missing | — |
| Axis discontinuities | Missing | — |
| Colour bars | Missing | — |
| Scaling | Partial | Automatic ticks, with optional ranges |
| Logarithmic axes | Partial | Scatter charts only |
| Error bars | Missing | — |
| Ticks | Partial | Automatic ticks; labels cannot be authored |
| Grid | Full | — |
| Annotations | Missing | — |
| Styles | Missing | — |
| Subplot alignment | Missing | — |
| Clipping | Partial | Function segments outside the range are omitted |
| Symbolic coordinates | Partial | Bar and line charts use category names |
| Regression fits | Missing | — |

## listings

Manual: listings 1.11b user guide and reference sections 4.2–4.7. Counted 19, full 5, partial 4, missing 10, not applicable 0. Coverage 47%, completeness 37%.

| Manual feature | Status | Note |
|---|---|---|
| Displayed listings | Full | — |
| Inline listings | Missing | — |
| Input from a file | Missing | — |
| Languages and highlighting | Missing | — |
| Styles | Missing | — |
| Special characters | Partial | Kept literally; tabs expand to four spaces |
| Line numbers | Full | — |
| First line number | Full | start= |
| Printed range | Full | lines= |
| Emphasised identifiers | Partial | Only whole lines can be highlighted |
| Titles and captions | Partial | The fence title becomes the listing title |
| Margins and line shape | Partial | Wrapped to the monospace width with a hanging continuation |
| Frames | Missing | — |
| Indexing | Missing | — |
| Column alignment | Missing | — |
| Escape to surrounding text | Missing | — |
| Language definitions | Missing | — |
| Multicolumn listings | Missing | — |
| Line references | Full | Each line is referenceable when the listing has an anchor |

## hyperref

Manual: hyperref 7.01u manual, sections 3–6. Counted 11, full 2, partial 6, missing 3, not applicable 2. Coverage 73%, completeness 45%.

| Manual feature | Status | Note |
|---|---|---|
| Implicit internal links | Partial | References, heading bookmarks and footnote back-links |
| Link commands | Partial | Markdown links and cross-references |
| Targets | Full | Content IDs, independent of page numbers |
| External URLs | Partial | Allowlisted https URLs only |
| Bookmarks | Partial | Generated from headings; no manual bookmark edits |
| PDF title and author | Full | — |
| Coloured links | Missing | — |
| Link borders | N/A | PDF appearance option |
| Page labels | Missing | — |
| Back references | Partial | Footnotes and bibliography entries can link back |
| PDF forms | Missing | — |
| Named references | Partial | Cross-references include the target kind |
| Driver options | N/A | LaTeX driver selection |

## cleveref

Manual: cleveref 0.21.4 manual, sections 2–10. Counted 10, full 4, partial 3, missing 3, not applicable 0. Coverage 70%, completeness 55%.

| Manual feature | Status | Note |
|---|---|---|
| Names from the target type | Full | — |
| Sorting multiple references | Full | — |
| Compressing consecutive numbers | Full | Runs of three or more |
| Reference ranges | Partial | Consecutive numbers inside a group compress; there is no separate start-end form |
| Sentence-case names | Full | [##id] |
| Page references | Missing | — |
| Custom reference names | Missing | — |
| Abbreviated names | Missing | — |
| Language support | Partial | English and zh-CN only |
| Hyperlink scope | Partial | Each number is its own link |

## biblatex

Manual: biblatex 3.23 manual, database guide and user guide sections 2–3. Counted 43, full 11, partial 10, missing 22, not applicable 0. Coverage 49%, completeness 37%.

| Manual feature | Status | Note |
|---|---|---|
| Entry fields | Partial | Common fields; TeX macros are not expanded |
| Dates | Partial | Four-digit year or ISO date |
| Crossref inheritance | Partial | Only inproceedings to proceedings and incollection to book |
| Standard styles | Partial | Default, IEEE and ACM |
| Name format | Partial | source, initials and full |
| Sorting | Partial | Citation order, author, pinyin |
| Citation command family | Partial | Numeric, author-year, narrative, author and year |
| Multiple bibliographies | Missing | — |
| Split bibliographies | Missing | — |
| Localization strings | Partial | English and Chinese |
| Data annotations | Missing | — |
| Related entries | Missing | — |
| Entry sets | Missing | — |
| Back references | Partial | Limited return links from bibliography entries |

The catalogue adds 29 counted items, with coverage 41% and completeness 40%. Those items are already included in the package totals above.

| Manual feature | Status | Note |
|---|---|---|
| article | Full | — |
| book | Full | — |
| mvbook | Missing | — |
| inbook | Missing | — |
| bookinbook | Missing | — |
| suppbook | Missing | — |
| booklet | Missing | — |
| collection | Missing | — |
| mvcollection | Missing | — |
| incollection | Full | — |
| suppcollection | Missing | — |
| dataset | Full | — |
| manual | Missing | — |
| misc | Full | — |
| online | Full | — |
| patent | Missing | — |
| periodical | Missing | — |
| suppperiodical | Missing | — |
| proceedings | Full | — |
| mvproceedings | Missing | — |
| inproceedings | Full | — |
| reference | Missing | — |
| mvreference | Missing | — |
| inreference | Missing | — |
| report | Partial | Read as techreport |
| set | Missing | — |
| software | Full | — |
| thesis | Full | — |
| unpublished | Full | — |

## natbib

Manual: natbib 8.31b manual, sections 2–5. Counted 14, full 5, partial 3, missing 6, not applicable 0. Coverage 57%, completeness 46%.

| Manual feature | Status | Note |
|---|---|---|
| Parenthetical citation | Full | [@key] |
| Textual citation | Full | [+@key] |
| Full author list | Missing | — |
| Pre-notes and post-notes | Partial | Page locators , p. and , pp. |
| Author only | Full | [@key author] |
| Year only | Full | [@key year] |
| Author-year without parentheses | Missing | — |
| Compressed numeric citations | Partial | Requires a style switch |
| Same-year disambiguation | Full | — |
| Forced capitalised names | Missing | — |
| Citation aliases | Missing | — |
| Multiple bibliographies | Missing | — |
| Full names on first citation | Missing | — |
| Square or round brackets | Partial | Numeric uses brackets; author-year uses parentheses |

## graphicx

Manual: graphics bundle guide, section 4, graphicx keys. Counted 14, full 3, partial 3, missing 8, not applicable 2. Coverage 43%, completeness 32%.

| Manual feature | Status | Note |
|---|---|---|
| Include a graphics file | Full | PNG and JPEG |
| width | Partial | Percentage of the column |
| height | Missing | Height is limited only by remaining page space |
| totalheight | Missing | — |
| keepaspectratio | Full | Always proportional |
| scale | Missing | — |
| angle | Partial | Right angles only |
| origin | Missing | — |
| viewport and trim | Partial | crop=x,y,w,h in source pixels |
| clip | Full | Only the cropped region is kept |
| draft | Missing | — |
| Bounding box keys | N/A | For EPS/PDF bounding boxes |
| page | Missing | — |
| alt and actualtext | Missing | — |
| Vector and PDF formats | Missing | — |
| Box rotation and scaling | N/A | General box commands, not image inclusion |

## caption

Manual: caption 3.6 manual, sections 2–3. Counted 12, full 3, partial 5, missing 4, not applicable 0. Coverage 67%, completeness 46%.

| Manual feature | Status | Note |
|---|---|---|
| Formatting | Partial | Fixed figure and table names with numbers |
| Justification | Missing | — |
| Fonts | Partial | Size can change through the stylesheet |
| Margins | Missing | — |
| Styles | Missing | — |
| Skips | Full | caption-gap |
| Lists of figures and tables | Missing | — |
| Names | Full | English and Chinese |
| Types | Partial | Figures and tables |
| Position | Full | caption=top or bottom |
| Continued captions | Partial | Table continued: |
| Caption outside a float | Partial | The caption stays with the object |

## subcaption

Manual: subcaption 1.6 manual, sections 2–11. Counted 9, full 4, partial 2, missing 3, not applicable 1. Coverage 67%, completeness 56%.

| Manual feature | Status | Note |
|---|---|---|
| Subcaption box | Full | @panels |
| Subcaptions | Full | — |
| Sub-references | Full | — |
| Subcaption format | Partial | Fixed as (a), (b), (c), (d) |
| References without subcaptions | Missing | — |
| Numbering | Full | — |
| Options | Partial | Column count, alignment and weight |
| Caption placement inside panels | Missing | — |
| Abbreviated commands | N/A | LaTeX command aliases |
| subfloat | Missing | — |

## booktabs

Manual: booktabs 1.61803398 manual, sections 2–4. Counted 9, full 7, partial 1, missing 1, not applicable 0. Coverage 89%, completeness 83%.

| Manual feature | Status | Note |
|---|---|---|
| Top rule | Full | — |
| Mid rule | Full | — |
| Bottom rule | Full | — |
| Partial rules | Missing | — |
| Rule widths | Partial | Outer rules are heavier and the header rule is lighter; widths are not set per rule |
| Rule spacing | Full | table-rule-gap |
| Extra row spacing | Full | table-row-padding |
| Formal tables without vertical rules | Full | — |
| Use with multi-page tables | Full | — |

## tabularx

Manual: tabularx 2.12a manual. Counted 6, full 3, partial 1, missing 2, not applicable 1. Coverage 67%, completeness 58%.

| Manual feature | Status | Note |
|---|---|---|
| Stretch columns | Full | * and 2* |
| Target table width | Partial | The table uses the current column width |
| Fixed and stretch columns together | Full | — |
| Content minimum width | Full | auto |
| Extra column types | Missing | — |
| Footnotes in cells | Missing | — |
| Nesting | N/A | LaTeX environment nesting |

## longtable

Manual: longtable 4.28 manual, user sections. Counted 10, full 7, partial 1, missing 2, not applicable 1. Coverage 80%, completeness 75%.

| Manual feature | Status | Note |
|---|---|---|
| Page breaks | Full | — |
| First head | Partial | The same header is repeated |
| Continuation head | Full | — |
| Foot | Missing | — |
| Last foot | Missing | — |
| Caption | Full | — |
| Continuation text | Full | continued: |
| Multicolumn cells | Full | > |
| Chunk alignment | N/A | LaTeX multi-pass alignment |
| Table label | Full | — |
| Repeated header at column breaks | Full | — |

## multirow

Manual: multirow 2.9 manual, sections 3–5. Counted 8, full 1, partial 3, missing 4, not applicable 1. Coverage 50%, completeness 31%.

| Manual feature | Status | Note |
|---|---|---|
| Row-spanning cell | Full | ^ |
| Vertical position | Missing | — |
| Width of the spanned cell | Partial | Uses the column width |
| Coloured cells | Missing | — |
| Use with multi-page tables | Partial | A span group cannot break across pages |
| Tall entries | Partial | Cells can wrap |
| bigstrut | Missing | — |
| bigdelim | Missing | — |
| Column span | N/A | Column spans belong to LaTeX \multicolumn, not the multirow manual; this system uses > |

## amsmath

Manual: amsmath user guide, sections 3–9. Counted 17, full 3, partial 8, missing 6, not applicable 0. Coverage 65%, completeness 41%.

| Manual feature | Status | Note |
|---|---|---|
| Single equation | Full | — |
| Split without alignment | Partial | Narrow columns can break at math boundaries |
| Split with alignment | Partial | @align with one axis |
| Unaligned equation groups | Partial | gather can be rendered inside math, but not as a numbered document group |
| Mutually aligned groups | Partial | @align |
| Multiple alignment points | Missing | — |
| Tag placement | Missing | — |
| Equation numbering | Full | — |
| Custom tags | Missing | \tag is rejected |
| Suppressing numbers | Full | \notag |
| Subordinate numbers | Missing | — |
| Matrices | Partial | Supported by the math renderer, without a separate document command |
| cases | Partial | Supported by the math renderer |
| Operator names | Partial | Depends on the MicroTeX subset |
| Text in math | Partial | Depends on the MicroTeX subset |
| Math fonts | Missing | — |
| Commutative diagrams | Missing | — |

## amsthm

Manual: amsthm 2.20.3 manual, sections 2–5. Counted 15, full 7, partial 7, missing 1, not applicable 0. Coverage 93%, completeness 70%.

| Manual feature | Status | Note |
|---|---|---|
| Theorem-like environments | Full | — |
| Custom heading text | Partial | @set label |
| Unnumbered environments | Partial | proof and remark are unnumbered |
| Optional heading note | Partial | Command title |
| Independent counters | Partial | Available through @set counter |
| Shared counters | Full | Theorem, lemma, proposition and corollary share a section counter |
| Numbering within sections | Full | — |
| plain style | Full | Theorem-like environments use emphasised text |
| definition style | Partial | definition and similar commands use text style |
| remark style | Partial | remark is unnumbered |
| Custom theorem styles | Missing | — |
| Proof environment | Full | — |
| Custom proof heading | Full | — |
| End mark | Full | — |
| End mark placement | Partial | Placed on the last paragraph or display |

## algorithm2e

Manual: algorithm2e 5.2 manual, sections 6–11. Counted 17, full 6, partial 6, missing 5, not applicable 0. Coverage 71%, completeness 53%.

| Manual feature | Status | Note |
|---|---|---|
| algorithm environment | Full | — |
| procedure environment | Partial | A procedure line inside an algorithm, not a separate environment |
| function environment | Partial | A function line inside an algorithm |
| Input and output | Full | — |
| Caption | Full | — |
| Line numbers | Full | — |
| Line labels | Full | — |
| Comments | Full | — |
| Conditionals | Partial | Written by indentation, without keyword typography |
| Switch | Partial | Written by indentation |
| Loops | Partial | Written by indentation |
| End keywords | Missing | — |
| boxed, ruled and plain layouts | Missing | — |
| List of algorithms | Missing | — |
| Keyword languages | Missing | — |
| Custom keywords | Missing | — |
| Math in algorithms | Partial | Step text has limited math support |

## siunitx

Manual: siunitx 3.6.8 manual, sections 3 and 4. Counted 17, full 3, partial 5, missing 9, not applicable 0. Coverage 47%, completeness 32%.

| Manual feature | Status | Note |
|---|---|---|
| Number parsing | Partial | Measurements parse decimals and exponents |
| Lists, products and ranges | Missing | — |
| Angles | Missing | — |
| Durations | Partial | Conversion supports min and h |
| Units | Partial | A set of SI units and prefixes |
| Unit macros and abbreviations | Missing | — |
| New units and macros | Missing | — |
| Quantities | Full | @measure |
| Single uncertainty | Full | — |
| Multiple uncertainties | Full | — |
| Asymmetric uncertainty | Missing | — |
| Uncertainty descriptors | Missing | — |
| Complex numbers | Missing | — |
| Numeric table columns | Partial | Decimal columns align automatically; there is no S column specification |
| Numbers and units in one column | Partial | Scientific cells can align |
| Localization | Missing | — |
| Printing options | Missing | — |

## mhchem

Manual: mhchem 4.10 manual, user sections. Counted 16, full 7, partial 3, missing 6, not applicable 1. Coverage 62%, completeness 53%.

| Manual feature | Status | Note |
|---|---|---|
| Chemical equations | Full | — |
| Formulae | Full | — |
| Charges | Full | — |
| Oxidation states | Missing | — |
| Stoichiometric numbers | Partial | Integer coefficients |
| Isotopes | Full | — |
| Parentheses and brackets | Partial | Parentheses can nest |
| States of aggregation | Full | — |
| Radical dots | Missing | — |
| Variable subscripts | Missing | — |
| Greek characters | Missing | — |
| Addition compounds | Full | — |
| Bonds | Missing | — |
| Arrow types | Partial | -> and <-> |
| Arrow conditions | Full | — |
| Precipitate and gas symbols | Missing | — |
| Balance check | N/A | The mhchem manual specifies typesetting, not balance; this system separately checks atoms and charge |

## geometry

Manual: geometry 6.3a manual, sections 4–6. Counted 15, full 4, partial 5, missing 6, not applicable 1. Coverage 60%, completeness 43%.

| Manual feature | Status | Note |
|---|---|---|
| Paper size | Partial | Several paper names and absolute sizes |
| Custom paper size | Full | — |
| Landscape | Full | — |
| Four margins | Partial | The stylesheet can set margins; the body @page form uses one margin |
| Uniform margin | Full | — |
| Body width and height | Partial | Derived from paper and margins |
| Scale | Missing | — |
| Twoside | Partial | The gutter swaps on odd and even pages |
| Binding offset | Full | gutter |
| Include head and foot | Missing | — |
| Include margin notes | Missing | — |
| Centering | Missing | — |
| Mid-document geometry change | Missing | — |
| Show frame | Missing | — |
| Auto-completion of omitted dimensions | Partial | Unspecified targets use a default margin |
| Columns | N/A | The geometry manual does not define columns; the page command separately supports 1 to 4 columns |

## xcolor

Manual: xcolor 3.02 manual, section 2 user interface. Counted 13, full 1, partial 2, missing 10, not applicable 0. Coverage 23%, completeness 15%.

| Manual feature | Status | Note |
|---|---|---|
| Colour models | Partial | RGB, hex and named colours |
| Predefined colours | Partial | A set of CSS names |
| Colour definitions | Missing | — |
| Text colour | Full | — |
| Coloured boxes | Missing | — |
| Colour in math | Missing | — |
| Mix expressions | Missing | — |
| Tints, shades and complements | Missing | — |
| Colour series | Missing | — |
| Blending and masking | Missing | — |
| Row colours | Missing | — |
| Drawing colours | Missing | — |
| Page colour | Missing | — |

## babel

Manual: babel 26.17 user guide, sections 1–5. Counted 11, full 2, partial 4, missing 5, not applicable 1. Coverage 55%, completeness 36%.

| Manual feature | Status | Note |
|---|---|---|
| Monolingual document | Partial | Default English, or @article zh-CN |
| Multilingual document | Missing | — |
| Supported languages | Partial | English and Simplified Chinese labels |
| Language selectors | Missing | — |
| Caption localization | Full | — |
| Hyphenation | Partial | US English patterns |
| Shorthands | Missing | — |
| Dates | Missing | — |
| Fonts and Unicode | Full | — |
| Complex scripts | Partial | Shaping and bidi are implemented; babel language switching is not |
| BCP 47 tags | Missing | — |
| ini customization | N/A | babel internal language data |

## microtype

Manual: microtype 3.2d manual, sections 3–8. Counted 8, full 0, partial 2, missing 6, not applicable 2. Coverage 25%, completeness 12%.

| Manual feature | Status | Note |
|---|---|---|
| Character protrusion | Partial | CJK hanging and partial optical margins |
| Font expansion | Missing | — |
| Tracking | Missing | — |
| Additional kerning | Missing | — |
| Interword spacing | Partial | Justification adjusts word spacing and CJK-Latin gaps |
| Character inheritance | N/A | microtype configuration mechanism |
| Font selection | Missing | — |
| Disabling ligatures | Missing | — |
| Letterspacing commands | Missing | — |
| Configuration files | N/A | microtype configuration files |

## Coverage and completeness answer different questions

Coverage asks whether the manual capability has any usable path. Completeness asks whether that path matches the manual. graphicx, for example, gains coverage from crop, rotation and proportional scaling, while height, arbitrary angles and vector formats remain missing, so completeness stays lower.

The tables do not treat a LaTeX macro name as a TyPiSet command. A match is a typesetting task the author can complete.
