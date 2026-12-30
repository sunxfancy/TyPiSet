# LaTeX package coverage and completeness

[中文版](LATEX_MAP.zh-CN.md) · [Roadmap](ROADMAP.md) · [Markdown](MARKDOWN.md)

This note scores TyPiSet against each package user manual, item by item. The inventory uses the manual's user features and, where the manual is a catalogue, the catalogue entries themselves, such as circuitikz component families and biblatex entry types. Installation notes, implementation code, acknowledgements and driver options outside the author interface are marked not applicable and left out of the ratios.

## Scoring

- **Full**: the manual capability is available through TyPiSet grammar.
- **Partial**: a recognisable subset exists. The note states the gap.
- **Missing**: there is no corresponding capability.
- **N/A**: the item only makes sense inside a LaTeX engine, an external program, or package configuration.

Counted items = full + partial + missing. Coverage = (full + partial) / counted. Completeness = (full + 0.5 × partial) / counted. A partial item adds half to completeness, so coverage can sit well above completeness.

The manuals used here are circuitikz 1.8.7, pgf-umlsd 0.7, tikz-timing 0.7f, pgfgantt 5.0a, pgfplots 1.18.3, listings 1.11b, hyperref 7.01u, cleveref 0.21.4, biblatex 3.23, natbib 8.31b, the graphicx guide, caption 3.6, subcaption 1.6, booktabs, tabularx 2.12a, longtable 4.28, multirow 2.9, the amsmath user guide, amsthm 2.20.3, algorithm2e 5.2, siunitx 3.6.8, mhchem 4.10, geometry 6.3a, xcolor 3.02, babel 26.17 and microtype 3.2d. The comparison uses exported pages from the merged coverage tree. A capability counts only when the exported page or a measured export shows it.

## Summary

| Package | Counted | Full | Partial | Missing | N/A | Coverage | Completeness |
|---|---:|---:|---:|---:|---:|---:|---:|
| circuitikz | 37 | 0 | 37 | 0 | 0 | 100% | 50% |
| pgf-umlsd | 13 | 7 | 6 | 0 | 0 | 100% | 77% |
| tikz-timing | 22 | 9 | 13 | 0 | 0 | 100% | 70% |
| pgfgantt | 13 | 3 | 10 | 0 | 0 | 100% | 62% |
| pgfplots / charts | 49 | 9 | 40 | 0 | 2 | 100% | 59% |
| listings | 19 | 6 | 13 | 0 | 0 | 100% | 66% |
| hyperref | 11 | 2 | 9 | 0 | 2 | 100% | 59% |
| cleveref | 10 | 5 | 5 | 0 | 0 | 100% | 75% |
| biblatex | 43 | 5 | 38 | 0 | 0 | 100% | 56% |
| natbib | 14 | 9 | 5 | 0 | 0 | 100% | 82% |
| graphicx | 14 | 4 | 10 | 0 | 2 | 100% | 64% |
| caption | 12 | 6 | 6 | 0 | 0 | 100% | 75% |
| subcaption | 9 | 5 | 4 | 0 | 1 | 100% | 78% |
| booktabs | 9 | 7 | 2 | 0 | 0 | 100% | 89% |
| tabularx | 6 | 3 | 3 | 0 | 1 | 100% | 75% |
| longtable | 10 | 7 | 3 | 0 | 1 | 100% | 85% |
| multirow | 8 | 1 | 7 | 0 | 1 | 100% | 56% |
| amsmath | 17 | 4 | 13 | 0 | 0 | 100% | 62% |
| amsthm | 15 | 8 | 7 | 0 | 0 | 100% | 77% |
| algorithm2e | 17 | 7 | 10 | 0 | 0 | 100% | 71% |
| siunitx | 17 | 3 | 14 | 0 | 0 | 100% | 59% |
| mhchem | 16 | 6 | 10 | 0 | 1 | 100% | 69% |
| geometry | 15 | 5 | 10 | 0 | 1 | 100% | 67% |
| xcolor | 13 | 6 | 7 | 0 | 0 | 100% | 73% |
| babel | 11 | 2 | 9 | 0 | 1 | 100% | 59% |
| microtype | 8 | 0 | 8 | 0 | 2 | 100% | 50% |
| **Total** | **428** | **129** | **299** | **0** | **15** | **100%** | **65%** |

Across 26 packages the inventory counts 428 items: 129 full, 299 partial, 0 missing, and 15 not applicable. Coverage is 100%. Completeness is 65%.

A high coverage figure often means one usable path through the manual. Low completeness is concentrated in catalogue features: component families, plot types, bibliography types and typographic controls.

## circuitikz

Manual: CircuiTikZ 1.8.7 user manual, sections 3–5 and component list 4.1–4.26. Counted 37, full 0, partial 37, missing 0, not applicable 0. Coverage 100%, completeness 50%.

| Manual feature | Status | Note |
|---|---|---|
| Path-style components | Partial | Straight rails and grounded shunts; branches stay on the rail grammar |
| Node-style components | Partial | place draws a symbol; gates and displays on the family page stay unwired |
| Component labels | Partial | Labels come from the component text |
| Voltage labels | Partial | The parts page prints Vin beside the path |
| Current labels | Partial | The parts page draws a current arrow labelled Iin |
| Mirroring and inversion | Partial | The mirror probe flips the zener |
| Ground symbols | Partial | Shunts end in a three-stroke ground |
| Supply symbols | Partial | The family page draws a VCC bar |
| Subcircuits | Partial | A labelled box shows IN, OUT and R2 2k; the internal resistor is not laid out |
| Styles and sizes | Partial | style american changes the resistor stroke; sizes stay fixed |
| European and American symbols | Partial | European resistors are rectangles and American resistors are zigzags |

The catalogue adds 26 counted items, with coverage 100% and completeness 50%. Those items are already included in the package totals above.

| Manual feature | Status | Note |
|---|---|---|
| 4.1 Grounds and supplies | Partial | VCC bar and three-stroke ground |
| 4.2 Resistive bipoles | Partial | Rectangular and zigzag resistors, plus an American zigzag potentiometer |
| 4.3 Capacitors and inductors | Partial | Plates for C1 100nF and a coil for L1 1mH; family variants are not shown |
| 4.4 Diodes | Partial | A plain diode and a mirrored zener |
| 4.5 Sources | Partial | Battery symbol on the family and parts pages |
| 4.6 Instruments | Partial | Ammeter circle |
| 4.7 Mechanical analogies | Partial | Spring drawn as a zigzag, close to the potentiometer stroke |
| 4.8 Miscellaneous bipoles | Partial | Lamp circle |
| 4.9 Buses | Partial | Bus labelled DATA/8 |
| 4.10 Crossings | Partial | Crossing dashes |
| 4.11 Arrows | Partial | Current arrow |
| 4.12 Terminals | Partial | Connector notch used for terminals |
| 4.13 Connectors | Partial | Connector notch |
| 4.14 Block-diagram components | Partial | Labelled adc box |
| 4.15 Transistors | Partial | Wired NPN transistor |
| 4.16 Tubes | Partial | Simplified triode and pentode envelopes |
| 4.17 RF components | Partial | Antenna to ground |
| 4.18 Electromechanical devices | Partial | Motor circle |
| 4.19 Transformers | Partial | Unwired transformer |
| 4.20 Amplifiers | Partial | Unwired op-amp triangle |
| 4.21 Switches | Partial | Push switch |
| 4.22 Logic gates | Partial | Unwired AND and OR gates |
| 4.23 Flip-flops | Partial | Labelled DFF box |
| 4.24 Multiplexers | Partial | MUX trapezoid |
| 4.25 Chips | Partial | Labelled 74HC00 box |
| 4.26 Seven-segment displays | Partial | Seven-segment digit 8 |

## pgf-umlsd

Manual: pgf-umlsd 0.7 manual, sections 1–3. Counted 13, full 7, partial 6, missing 0, not applicable 0. Coverage 100%, completeness 77%.

| Manual feature | Status | Note |
|---|---|---|
| Participants | Partial | instance is underlined and thread is boxed; a six-party chart overlaps D and E and drops F |
| Participant spacing | Partial | spacing 120 is accepted; the range is 40 to 120 |
| Style customization | Full | Sequence 1, Sequence 2 and Sequence 3 draw boxed, plain and open participants |
| Call with return | Full | Call arrow and dashed return |
| Self call | Full | Nested self-call parse and self-message retry |
| Message call without return | Full | Plain message arrow |
| Nested calls and activation bars | Full | Nested calls and activation bars |
| Instantaneous message | Full | Solid call arrow |
| Delayed slanted message | Full | Slanted delayed message later |
| Interaction fragment | Partial | Nested opt and loop; alt is also accepted; other fragment kinds are absent |
| Level adjustment | Partial | level 2 moves the second message down the lifeline |
| Lifeline bias | Partial | bias Cache 20 shifts the Cache header; six parties still collide |
| Timing annotations | Partial | Timing mark t0 sits on the lifeline |

## tikz-timing

Manual: tikz-timing 0.7f manual, sections 2–4. Counted 22, full 9, partial 13, missing 0, not applicable 0. Coverage 100%, completeness 70%.

| Manual feature | Status | Note |
|---|---|---|
| High H | Full | Written as 1 or H |
| Low L | Full | Written as 0 or L |
| High impedance Z | Full | High-impedance centre line |
| Undefined X | Full | Crossed unknown slot |
| Data cell D | Partial | Data cell with crossing ends; the label form is =A5= |
| Unknown data U | Partial | U draws crossings |
| Toggle T | Partial | T draws a short tick on the high level |
| Clock C | Full | Clock slots, including 4C |
| Metastable M | Partial | M draws a metastable crossing |
| Glitch G | Partial | G draws a glitch bump |
| Space S | Partial | S leaves the first half blank and rises in the second half |
| Half-width lowercase characters | Full | Lowercase hl draws a half-slot square wave |
| Repeat width | Partial | 4C occupies four clock slots |
| Character groups | Partial | Braced groups such as 4{hl} |
| Meta-characters | Partial | meta P HL expands PP to HL HL |
| Multi-signal table | Full | Several named signals share one chart |
| Slot grid | Full | Numbered slot grid |
| Inline nodes | Partial | Mark peak sits on the waveform and collides with the trace |
| Clock-arrow library | Full | Clock edges carry arrows |
| Either-transition library | Partial | uncertain turns an HL transition into a crossing, the same mark as M |
| Overlay library | Partial | overlay draws a box around the named signal |
| Inline timing in text | Partial | The waveform appears between the surrounding sentences, on its own line |

## pgfgantt

Manual: pgfgantt 5.0a user guide, sections 2.3–2.9. Counted 13, full 3, partial 10, missing 0, not applicable 0. Coverage 100%, completeness 62%.

| Manual feature | Status | Note |
|---|---|---|
| Time-slot canvas | Partial | Hour, week and month canvases; each hour column repeats the day title |
| Date formats | Partial | ISO dates, dotted dates and slash dates |
| Title lines | Partial | Month titles; the month canvas prints 2026 twice and then 2026 Mar |
| Vertical rules | Partial | Vertical rules on the hour chart |
| Bars | Full | Task bars |
| Groups | Partial | Nested Hardware and Board groups |
| Milestones | Full | Kickoff and Ship diamonds |
| Progress | Partial | Layout bar filled to 50% with a 50% label |
| Label formatting | Partial | Task names sit beside the bars |
| Finish-to-start links | Full | Finish-to-start arrow from Fab to Ship |
| Other link types | Partial | ss, ff and sf arrows are drawn; the sample Freeze diamond sits on the first rule |
| Custom chart elements | Partial | Standup note, today line and extra vertical rule |
| Appearance keys | Partial | Boxed bars and a progress fill |

## pgfplots / charts

Manual: PGFPlots 1.18.3 manual, section 4 reference, excluding dialect notes and internals. Counted 49, full 9, partial 40, missing 0, not applicable 2. Coverage 100%, completeness 59%.

| Manual feature | Status | Note |
|---|---|---|
| Axis environments | Partial | Function plots and data charts remain separate commands |
| Coordinate lists | Partial | Numeric coordinate lists |
| Coordinates from tables | Full | Named tables |
| Mathematical expressions | Partial | log10 and exponential response plots |
| Expressions with file data | Full | Plot 6 reads pts.txt and applies y^2 |
| gnuplot | N/A | Depends on an external program |
| External shell programs | N/A | Depends on an external program |
| External graphics as plot sources | Partial | A graphic plot draws a filled curve from profile.png |
| Coordinates from files | Partial | file: #pts plots a named table; file: pts.txt is rejected |
| Linear plots | Full | Linear series |
| Smooth plots | Partial | smooth densifies three points into a polyline |
| Constant plots | Partial | stairs draws a constant step plot |
| Bar plots | Full | Bar chart |
| Histograms | Partial | Filled histogram without bin labels |
| Box plots | Partial | Boxplots with quartiles and a legend |
| Comb plots | Partial | Comb stems |
| Quiver plots | Partial | Quiver arrows along a polyline |
| Stacked plots | Partial | Stacked bars with a legend |
| Area plots | Partial | Hatched area |
| Closed filled plots | Partial | Closed hatched fill |
| Scatter plots | Full | Scatter marks |
| 1D mesh plots | Partial | 1D mesh drawn as vertical bars |
| Interrupted plots | Partial | Interrupted decay with an axis break near x=2 |
| Patch plots | Partial | Patch triangle |
| Image matrix plots | Partial | Hatch matrix with a hatch-map swatch |
| Polar axes | Partial | Cardioid on a polar grid |
| Tieline plots | Partial | Tieline draws the second series and a vertical line at x=1 |
| Smith charts | Partial | Smith chart with resistance and reactance arcs |
| Three-dimensional plots | Partial | Isometric mesh z = x^2 + y^2 |
| Markers | Partial | Square marks on the axis sample |
| Line styles | Partial | Dashed fit and dashed second cycle series |
| Plot colours | Full | Plot 9 paints a crimson stroke |
| Colour maps | Partial | Hatch density stands in for a colour map |
| Cycle lists | Partial | Cycle plot uses different marks and a dashed second line |
| Axis labels | Partial | xlabel time and ylabel Amplitude; the legend also prints amplitude |
| Legends | Partial | Legends on the axis and chart samples |
| Axis line styles | Partial | Boxed axes |
| Two ordinates | Full | Plot 8 places current on the right axis |
| Axis discontinuities | Partial | Axis break on the interrupted plot |
| Colour bars | Partial | Hatch swatch beside the matrix |
| Scaling | Partial | Automatic ticks and authored ranges |
| Logarithmic axes | Partial | Log response with ticks 10, 20, 50 and 100 |
| Error bars | Partial | Vertical error bars and bar whiskers |
| Ticks | Partial | Authored ticks 0 to 4 and 0 to 1 |
| Grid | Full | Grid lines |
| Annotations | Partial | Text annotation on the axis sample |
| Styles | Full | Plot 12, Plot 13 and Plot 14 use named style sets |
| Subplot alignment | Partial | Grouped panels P1 and P2 |
| Clipping | Partial | Function segments outside the range are omitted |
| Symbolic coordinates | Partial | Category names on bar charts |
| Regression fits | Partial | Dashed fit labelled fit 0.01x+0.56 |

## listings

Manual: listings 1.11b user guide and reference sections 4.2–4.7. Counted 19, full 6, partial 13, missing 0, not applicable 0. Coverage 100%, completeness 66%.

| Manual feature | Status | Note |
|---|---|---|
| Displayed listings | Full | Displayed listing with a title |
| Inline listings | Partial | @inline italic add works; the bracket form [language=python] prints literally |
| Input from a file | Full | Listing 1 prints sample.py, including loop_once |
| Languages and highlighting | Partial | Python keywords in blue; custom loop and halt are not clearly bold on the listing probe |
| Styles | Partial | Dashed frame and blue keywords |
| Special characters | Partial | Source characters stay literal |
| Line numbers | Full | Line numbers |
| First line number | Full | start=10 prints the first kept line as 11 |
| Printed range | Full | lines=2-3 prints beta and gamma |
| Emphasised identifiers | Partial | emph add is bold |
| Titles and captions | Partial | Fence title becomes the listing title |
| Margins and line shape | Partial | Listing stays inside a dashed frame |
| Frames | Partial | Dashed frame |
| Indexing | Partial | Index lists tokens, including The and a |
| Column alignment | Full | Listing 2 expands flexible columns and Listing 3 keeps fixed columns |
| Escape to surrounding text | Partial | escape=@@ turns the comment italic |
| Language definitions | Partial | Custom language name is accepted; bold custom keywords were not clear on the listing page |
| Multicolumn listings | Partial | Two-column listing |
| Line references | Partial | Index entries point to Listing 1:1 |

## hyperref

Manual: hyperref 7.01u manual, sections 3–6. Counted 11, full 2, partial 9, missing 0, not applicable 2. Coverage 100%, completeness 59%.

| Manual feature | Status | Note |
|---|---|---|
| Implicit internal links | Partial | References and heading links |
| Link commands | Partial | Markdown links and cross-references |
| Targets | Full | Content IDs |
| External URLs | Partial | https URLs, drawn green |
| Bookmarks | Partial | Heading bookmarks plus one manual bookmark |
| PDF title and author | Full | PDF title and author from the manuscript |
| Coloured links | Partial | External links green and internal links blue |
| Link borders | N/A | PDF appearance option |
| Page labels | Partial | Roman page label i |
| Back references | Partial | Page note on page 1 |
| PDF forms | Partial | Text, checkbox, combo and button widgets |
| Named references | Partial | Named link includes the target kind |
| Driver options | N/A | LaTeX driver selection |

## cleveref

Manual: cleveref 0.21.4 manual, sections 2–10. Counted 10, full 5, partial 5, missing 0, not applicable 0. Coverage 100%, completeness 75%.

| Manual feature | Status | Note |
|---|---|---|
| Names from the target type | Full | Theorem and claim names |
| Sorting multiple references | Full | Sorted theorem references |
| Compressing consecutive numbers | Full | Compressed numeric citations |
| Reference ranges | Full | Claims 1-3 |
| Sentence-case names | Partial | [##one] prints Claim 1; the page does not show a separate sentence form |
| Page references | Partial | Page reference prints English page 1 under a French locale |
| Custom reference names | Full | Custom name Claim |
| Abbreviated names | Partial | Abbreviation Thm 1 |
| Language support | Partial | French headings Théorème; the reference sentence stays English |
| Hyperlink scope | Partial | Each number is its own link |

## biblatex

Manual: biblatex 3.23 manual, database guide and user guide sections 2–3. Counted 43, full 5, partial 38, missing 0, not applicable 0. Coverage 100%, completeness 56%.

| Manual feature | Status | Note |
|---|---|---|
| Entry fields | Partial | Common fields; title-only types omit identifying fields |
| Dates | Partial | Four-digit years |
| Crossref inheritance | Partial | inbook prints the parent book and pages 1-20 |
| Standard styles | Partial | Default, IEEE, ACM and author-year |
| Name format | Partial | Source order and initials |
| Sorting | Partial | Citation order and author order |
| Citation command family | Partial | Numeric, author-year, narrative, author and year |
| Multiple bibliographies | Partial | Notes bibliography beside References |
| Split bibliographies | Partial | A local citation prints its own Notes list |
| Localization strings | Partial | English and Chinese labels |
| Data annotations | Full | The coverage page cites an annotated entry |
| Related entries | Full | The coverage page cites a related entry |
| Entry sets | Partial | A set nests its members |
| Back references | Partial | Limited return links |

The catalogue adds 29 counted items, with coverage 100% and completeness 55%. Those items are already included in the package totals above.

| Manual feature | Status | Note |
|---|---|---|
| article | Full | Journal, volume and pages |
| book | Full | Publisher |
| mvbook | Partial | Title mvbook. Press |
| inbook | Partial | Chapter. Book, 3-9 |
| bookinbook | Partial | Title bookinbook. Press |
| suppbook | Partial | Title suppbook. Press |
| booklet | Partial | Title booklet. Press |
| collection | Partial | Title collection. Press |
| mvcollection | Partial | Title mvcollection. Press |
| incollection | Partial | Essay. Essays |
| suppcollection | Partial | Title suppcollection. Press |
| dataset | Partial | Title dataset. Data set, Press |
| manual | Partial | Guide, without the organization line on the all-types page |
| misc | Partial | Title misc. Press |
| online | Partial | Site and URL |
| patent | Partial | Device. US1 |
| periodical | Partial | Quarterly with an editor |
| suppperiodical | Partial | Title suppperiodical |
| proceedings | Partial | Title proceedings. Press |
| mvproceedings | Partial | Title mvproceedings. Press |
| inproceedings | Full | Conference name on the Hopper entry |
| reference | Partial | Title reference. Press |
| mvreference | Partial | Title mvreference. Press |
| inreference | Partial | Entry. Handbook |
| report | Partial | Memo. Lab, report |
| set | Partial | Set lists the member article and book |
| software | Partial | Title software. Software, Press |
| thesis | Partial | Dissertation. Thesis, Uni |
| unpublished | Partial | Title unpublished. Press |

## natbib

Manual: natbib 8.31b manual, sections 2–5. Counted 14, full 9, partial 5, missing 0, not applicable 0. Coverage 100%, completeness 82%.

| Manual feature | Status | Note |
|---|---|---|
| Parenthetical citation | Full | (Knuth, 1984) |
| Textual citation | Full | Hopper (1952) |
| Full author list | Full | [@pair1999*] prints Smith and Jones, 1999 |
| Pre-notes and post-notes | Partial | Page locators |
| Author only | Full | Author only Knuth |
| Year only | Full | Year only (1984) |
| Author-year without parentheses | Full | Knuth, 1984 |
| Compressed numeric citations | Partial | Numeric compression needs a style switch |
| Same-year disambiguation | Full | 1997a, 1997b and 1997c |
| Forced capitalised names | Full | [!@berg1999] prints Van Berg and De Vries |
| Citation aliases | Partial | Alias reprint |
| Multiple bibliographies | Partial | Notes and References |
| Full names on first citation | Full | The first citation prints Grace Murray Hopper |
| Square or round brackets | Partial | Numeric brackets and author-year parentheses |

## graphicx

Manual: graphics bundle guide, section 4, graphicx keys. Counted 14, full 4, partial 10, missing 0, not applicable 2. Coverage 100%, completeness 64%.

| Manual feature | Status | Note |
|---|---|---|
| Include a graphics file | Full | PNG figures |
| width | Partial | Percentage width |
| height | Partial | Package height=60pt stays 495 by 146; CSS height shrinks only when both img and figure are set, to 203 by 60 |
| totalheight | Full | totalheight=60pt draws a 203 by 60 figure |
| keepaspectratio | Full | Width changes keep the aspect ratio |
| scale | Partial | scale=0.4 shrinks to the same size as width=40% |
| angle | Partial | angle=25 tilts the Gaussian profile |
| origin | Partial | origin left shifts the rotated figure; the origin key is not yet the full graphicx set |
| viewport and trim | Partial | crop keeps the centre of the profile |
| clip | Full | Only the cropped region is drawn |
| draft | Partial | Draft placeholder box |
| Bounding box keys | N/A | For EPS/PDF bounding boxes |
| page | Partial | page selects PAGE-TWO |
| alt and actualtext | Partial | Alt text appears in the caption |
| Vector and PDF formats | Partial | SVG mark |
| Box rotation and scaling | N/A | General box commands, not image inclusion |

## caption

Manual: caption 3.6 manual, sections 2–3. Counted 12, full 6, partial 6, missing 0, not applicable 0. Coverage 100%, completeness 75%.

| Manual feature | Status | Note |
|---|---|---|
| Formatting | Partial | Fixed figure and table names with numbers |
| Justification | Full | Figure 15 wraps a justified caption onto a second line |
| Fonts | Partial | Caption size can follow the stylesheet |
| Margins | Partial | caption-margin 24pt moves the caption from x=50 to x=74 |
| Styles | Full | Figure 2 uses a hanging caption style |
| Skips | Full | caption-gap 24pt moves the caption down by 24pt |
| Lists of figures and tables | Full | List of figures and list of tables |
| Names | Full | English figure and table names |
| Types | Partial | Figures, tables, listings and algorithms |
| Position | Full | caption=top places the caption above the image |
| Continued captions | Partial | Long-table continuation text |
| Caption outside a float | Partial | The caption stays with the figure |

## subcaption

Manual: subcaption 1.6 manual, sections 2–11. Counted 9, full 5, partial 4, missing 0, not applicable 1. Coverage 100%, completeness 78%.

| Manual feature | Status | Note |
|---|---|---|
| Subcaption box | Full | Panel box |
| Subcaptions | Full | Subcaptions (A) and (a) |
| Sub-references | Full | Figure 1a and Figure 2a |
| Subcaption format | Partial | format=A and format=1; the default stays (a) |
| References without subcaptions | Partial | Figure 1a resolves while the panel still prints a label |
| Numbering | Full | Panel letters |
| Options | Partial | Column count on the panel sample |
| Caption placement inside panels | Full | Figure 16 places panel captions above the panels |
| Abbreviated commands | N/A | LaTeX command aliases |
| subfloat | Partial | subfloat prints (a) Solo |

## booktabs

Manual: booktabs 1.61803398 manual, sections 2–4. Counted 9, full 7, partial 2, missing 0, not applicable 0. Coverage 100%, completeness 89%.

| Manual feature | Status | Note |
|---|---|---|
| Top rule | Full | Top rule |
| Mid rule | Full | Header rule |
| Bottom rule | Full | Bottom rule |
| Partial rules | Partial | A rule under Base and New; trim is not shown |
| Rule widths | Partial | Outer rules look heavier; widths are not set per rule |
| Rule spacing | Full | Rule gap |
| Extra row spacing | Full | Row padding |
| Formal tables without vertical rules | Full | No vertical rules |
| Use with multi-page tables | Full | Rules on the continued table |

## tabularx

Manual: tabularx 2.12a manual. Counted 6, full 3, partial 3, missing 0, not applicable 1. Coverage 100%, completeness 75%.

| Manual feature | Status | Note |
|---|---|---|
| Stretch columns | Full | Stretch columns |
| Target table width | Partial | width 90% on the table sample |
| Fixed and stretch columns together | Full | Fixed and stretch columns together |
| Content minimum width | Full | Content minimum width |
| Extra column types | Partial | Column type A[1] |
| Footnotes in cells | Partial | Cell footnote [1] |
| Nesting | N/A | LaTeX environment nesting |

## longtable

Manual: longtable 4.28 manual, user sections. Counted 10, full 7, partial 3, missing 0, not applicable 1. Coverage 100%, completeness 85%.

| Manual feature | Status | Note |
|---|---|---|
| Page breaks | Full | The long table breaks across three pages |
| First head | Full | First page header Run | Value |
| Continuation head | Full | Continuation header Continued value |
| Foot | Partial | continued overlaps R14 on the first page and sits cleanly on the second |
| Last foot | Partial | end appears on a last page with no body rows |
| Caption | Full | Table caption |
| Continuation text | Full | (continued) |
| Multicolumn cells | Partial | The recount pages did not show a spanning cell |
| Chunk alignment | N/A | LaTeX multi-pass alignment |
| Table label | Full | Table label |
| Repeated header at column breaks | Full | Header repeated after the break |

## multirow

Manual: multirow 2.9 manual, sections 3–5. Counted 8, full 1, partial 7, missing 0, not applicable 1. Coverage 100%, completeness 56%.

| Manual feature | Status | Note |
|---|---|---|
| Row-spanning cell | Full | Merged labels on the span table |
| Vertical position | Partial | Top, bottom and centred labels |
| Width of the spanned cell | Partial | A 70pt label wraps inside the cell |
| Coloured cells | Partial | Centred colour label in blue |
| Use with multi-page tables | Partial | Iota group stays together on the next page |
| Tall entries | Partial | Wrapped top label |
| bigstrut | Partial | bigstrut row is present; the extra gap is slight |
| bigdelim | Partial | Brace beside Brace group |
| Column span | N/A | Column spans belong to LaTeX \multicolumn, not the multirow manual; this system uses > |

## amsmath

Manual: amsmath user guide, sections 3–9. Counted 17, full 4, partial 13, missing 0, not applicable 0. Coverage 100%, completeness 62%.

| Manual feature | Status | Note |
|---|---|---|
| Single equation | Full | Numbered display equations |
| Split without alignment | Partial | Narrow columns can still break a display |
| Split with alignment | Partial | Aligned systems with one axis |
| Unaligned equation groups | Partial | Gather rows stay centred and numbered |
| Mutually aligned groups | Partial | Aligned equation systems |
| Multiple alignment points | Partial | alignat lines up two equals signs |
| Tag placement | Partial | Left tag (Sum) |
| Equation numbering | Full | Equation numbers |
| Custom tags | Partial | Custom tag (Sum) replaces the number |
| Suppressing numbers | Full | \notag and \nonumber omit the number |
| Subordinate numbers | Partial | Subnumbers 5a and 5b |
| Matrices | Partial | Document matrix command |
| cases | Partial | Document cases command |
| Operator names | Partial | rank operator |
| Text in math | Partial | if and only if |
| Math fonts | Full | The math-font display shows blackboard, fraktur, calligraphic, bold, italic, sans and typewriter letters |
| Commutative diagrams | Partial | Commutative square with dashed vertical arrows |

## amsthm

Manual: amsthm 2.20.3 manual, sections 2–5. Counted 15, full 8, partial 7, missing 0, not applicable 0. Coverage 100%, completeness 77%.

| Manual feature | Status | Note |
|---|---|---|
| Theorem-like environments | Full | Theorem, definition and remark |
| Custom heading text | Partial | Heading text follows the environment name |
| Unnumbered environments | Full | Starred Theorem (Euler) has no number |
| Optional heading note | Full | Notes Euler and Unit interval |
| Independent counters | Partial | Independent counters through the environment settings |
| Shared counters | Full | Shared theorem counter |
| Numbering within sections | Full | Numbers 1.1 and 1.4 |
| plain style | Full | Emphasised theorem body |
| definition style | Partial | Definition uses a text body |
| remark style | Partial | Remark is unnumbered |
| Custom theorem styles | Partial | A declared Claim heading prints; custom style bodies remain limited |
| Proof environment | Full | Proof environment |
| Custom proof heading | Partial | The recount page shows the default Proof heading |
| End mark | Full | End mark box |
| End mark placement | Partial | qed: display places the mark after the proof |

## algorithm2e

Manual: algorithm2e 5.2 manual, sections 6–11. Counted 17, full 7, partial 10, missing 0, not applicable 0. Coverage 100%, completeness 71%.

| Manual feature | Status | Note |
|---|---|---|
| algorithm environment | Full | Algorithm float |
| procedure environment | Full | Standalone Procedure 1 |
| function environment | Full | Standalone Function 1 |
| Input and output | Full | Input line |
| Caption | Full | Algorithm caption |
| Line numbers | Full | Line numbers |
| Line labels | Full | Reference to Algorithm 1, line 1 |
| Comments | Partial | The comment prints literally as // keep the item |
| Conditionals | Partial | if and else with bold keywords |
| Switch | Partial | switch, case and endswitch are indented text |
| Loops | Partial | for and endfor |
| End keywords | Partial | endif and endfor |
| boxed, ruled and plain layouts | Partial | Ruled layout; boxed and plain were not on the recount page |
| List of algorithms | Partial | List of algorithms |
| Keyword languages | Partial | English keywords |
| Custom keywords | Partial | Custom loop and halt are bold on the algorithm probe |
| Math in algorithms | Partial | Step text can include a comparison |

## siunitx

Manual: siunitx 3.6.8 manual, sections 3 and 4. Counted 17, full 3, partial 14, missing 0, not applicable 0. Coverage 100%, completeness 59%.

| Manual feature | Status | Note |
|---|---|---|
| Number parsing | Partial | Decimals and scientific notation 1.2e3 |
| Lists, products and ranges | Partial | List 1.2 V, 1.4 V, 1.5 V and range 10 to 20 mA |
| Angles | Partial | 12.5 degrees |
| Durations | Partial | 90 min |
| Units | Partial | SI units and the unit product kg m/s |
| Unit macros and abbreviations | Partial | @unit kg prints kg and @unit \metre prints m |
| New units and macros | Partial | Declared unit thou |
| Quantities | Full | Measured quantities |
| Single uncertainty | Full | 12.340 +/- 0.015 V |
| Multiple uncertainties | Full | 1.2(3)(4) V |
| Asymmetric uncertainty | Partial | 1.25 +0.02 -0.01 V |
| Uncertainty descriptors | Partial | 4.2 V (rms) |
| Complex numbers | Partial | (3 + 4i) ohm |
| Numeric table columns | Partial | Decimal columns |
| Numbers and units in one column | Partial | S column rounds 12 to 12.0 |
| Localization | Partial | German decimal 12,5 V and a centred unit dot |
| Printing options | Partial | Conversion 1 thou = 0.0254 mm |

## mhchem

Manual: mhchem 4.10 manual, user sections. Counted 16, full 6, partial 10, missing 0, not applicable 1. Coverage 100%, completeness 69%.

| Manual feature | Status | Note |
|---|---|---|
| Chemical equations | Full | Reaction equations |
| Formulae | Full | Formulae |
| Charges | Full | Ionic charges |
| Oxidation states | Partial | Fe III |
| Stoichiometric numbers | Partial | Fractional coefficient 1/2 |
| Isotopes | Full | Mass number 14 on carbon |
| Parentheses and brackets | Partial | Square brackets in the copper complex |
| States of aggregation | Full | States (aq) and (s) |
| Radical dots | Partial | Radical products |
| Variable subscripts | Partial | Variable subscript n |
| Greek characters | Partial | Alpha letter |
| Addition compounds | Partial | Hydrate with five waters |
| Bonds | Partial | Single bond in ethane |
| Arrow types | Partial | Forward, reverse and equilibrium arrows |
| Arrow conditions | Full | Arrow conditions cathode and water |
| Precipitate and gas symbols | Partial | Precipitate and gas arrows |
| Balance check | N/A | The mhchem manual specifies typesetting, not balance; this system separately checks atoms and charge |

## geometry

Manual: geometry 6.3a manual, sections 4–6. Counted 15, full 5, partial 10, missing 0, not applicable 1. Coverage 100%, completeness 67%.

| Manual feature | Status | Note |
|---|---|---|
| Paper size | Partial | A4 landscape page |
| Custom paper size | Full | Custom page size |
| Landscape | Full | Landscape A4 |
| Four margins | Partial | Left margin 20 mm; the other three margins are set in the stylesheet |
| Uniform margin | Full | Uniform margin |
| Body width and height | Partial | Body starts at the left margin |
| Scale | Full | The coverage stylesheet sets scale 0.85 and the frame width is 361 |
| Twoside | Partial | Twoside gutter |
| Binding offset | Partial | Gutter key is accepted; odd and even pages were not remeasured |
| Include head and foot | Partial | includehead moves the title from y=50 to y=70 |
| Include margin notes | Full | The coverage page prints a margin note beside the frame |
| Centering | Partial | centering is set; the coverage frame still starts at x=95 with a right margin of 139 |
| Mid-document geometry change | Partial | A manuscript may declare a second page size; the recount page did not show the change |
| Show frame | Partial | Red frame from x=57 to x=757 |
| Auto-completion of omitted dimensions | Partial | Omitted sizes use the default margin |
| Columns | N/A | The geometry manual does not define columns; the page command separately supports 1 to 4 columns |

## xcolor

Manual: xcolor 3.02 manual, section 2 user interface. Counted 13, full 6, partial 7, missing 0, not applicable 0. Coverage 100%, completeness 73%.

| Manual feature | Status | Note |
|---|---|---|
| Colour models | Partial | Hex and named colours |
| Predefined colours | Partial | Named red and yellow |
| Colour definitions | Partial | A named colour paints the heading |
| Text colour | Full | Coloured text |
| Coloured boxes | Partial | Yellow paragraph band |
| Colour in math | Full | The coverage page colours inline E=mc^2 |
| Mix expressions | Full | The coverage stylesheet mixes red and blue |
| Tints, shades and complements | Full | The coverage page prints a shaded paragraph and a NavyBlue complement heading |
| Colour series | Full | Series ink-3 and ink-7 print on the coverage page |
| Blending and masking | Partial | A masked blue sample prints; blending remains limited |
| Row colours | Partial | Blue table cell Shared |
| Drawing colours | Full | The coverage flow drawing uses the stylesheet stroke colour |
| Page colour | Partial | Beige page colour |

## babel

Manual: babel 26.17 user guide, sections 1–5. Counted 11, full 2, partial 9, missing 0, not applicable 1. Coverage 100%, completeness 59%.

| Manual feature | Status | Note |
|---|---|---|
| Monolingual document | Partial | Default English, or a locale tag |
| Multilingual document | Partial | @locale de keeps a French paragraph |
| Supported languages | Partial | English, Chinese, German and French text |
| Language selectors | Partial | @locale and a paragraph lang attribute |
| Caption localization | Partial | Satz and Théorème headings; the reference word stays Claim |
| Hyphenation | Partial | US English hyphenation patterns |
| Shorthands | Full | The French paragraph prints aujourdʼhui, guillemets and a no-break space before the colon |
| Dates | Partial | Stylesheet lang de prints 3. April 2026; @locale de leaves April 3, 2026 |
| Fonts and Unicode | Full | Unicode text |
| Complex scripts | Partial | Shaping remains available; language switching does not select a script font |
| BCP 47 tags | Partial | @locale de is accepted; @article de is rejected |
| ini customization | N/A | babel internal language data |

## microtype

Manual: microtype 3.2d manual, sections 3–8. Counted 8, full 0, partial 8, missing 0, not applicable 2. Coverage 100%, completeness 50%.

| Manual feature | Status | Note |
|---|---|---|
| Character protrusion | Partial | Protrusion key is accepted; the measured Efficient width stays 42 pt |
| Font expansion | Partial | Expansion widens Efficient office WAVE To from 128.29 to 130.74 |
| Tracking | Partial | Paragraph letter-spacing 0.08em widens Efficient from 41.99 to 49.67 |
| Additional kerning | Partial | Extra kerning narrows the same phrase to 126.37 |
| Interword spacing | Partial | Justification adjusts word spacing |
| Character inheritance | N/A | microtype configuration mechanism |
| Font selection | Partial | typiset-fontset sans selects Helvetica |
| Disabling ligatures | Partial | Disabling ligatures widens office from 27.98 to 28.70 |
| Letterspacing commands | Partial | Paragraph letter-spacing; document-level letter-spacing does not change the width |
| Configuration files | N/A | microtype configuration files |

## Coverage and completeness answer different questions

Coverage asks whether the manual capability has any usable path. Completeness asks whether that path matches the manual. graphicx, for example, gains coverage from crop, a 25-degree rotation and an SVG mark, while the rotation origin and the package totalheight option still do not change the exported figure, so completeness stays lower.

The tables do not treat a LaTeX macro name as a TyPiSet command. A match is a typesetting task the author can complete.
