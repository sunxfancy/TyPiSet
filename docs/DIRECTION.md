# TyPiSet direction analysis

[简体中文](DIRECTION.zh-CN.md) · [Documentation](README.md)

This note records the 2026-12-30 discussion. It is a direction analysis for TyPiSet. The evidence is the repository as it stands and the public studies and discussions checked that day. Blogs and forum posts show what some authors said. They are not a census of any field.

## Conclusion

**We propose extending TyPiSet into a typesetting engine for both screen reading and print.** Keep the author's original sequence and designated print layout. Let readers gather passages, equations, figures and code from different chapters or documents around one question, with a way back to each source.

Consider a reader comparing throughput in two GPU reports. A wider screen alone will not bring the charts, precision and timing boundaries together. If only one report includes model loading, put that difference beside the numbers. **Reflow changes where content fits. Recomposition changes what readers see together and in what order.** Each needs its own design and evaluation.

Start with cross-chapter reading in ordinary Markdown, technical manuals and textbooks, then test across documents. Papers remain a demanding test of math, references, pagination and restyling. Quarto and R Markdown can supply computed results. TyPiSet should retain structure and provenance and lay out the material for different reading tasks. Replacing LaTeX, maximizing package counts and rebuilding scientific computing environments are low priorities.

Section 1 checks the implementation. Sections 2–8 retain the publication evidence and manuscript checks. Sections 9–12 cover other publications, reading research, recomposition and a proposed experiment. The new designs are proposals.

## 1. Where the system is

TyPiSet is a 0.1.0 prototype. It compiles Markdown to `.typs`. The reader lays the document out for a target size and exports PDF. Article mode already covers title, authors, abstract, keywords, citations, and BibTeX. Charts can read a table in the same document. Math keeps its TeX text.

The repository compared two real papers: AgentStop for ACM and VIS30K for IEEE. The comparison shows that the language can carry the title, citations, figures, tables, and references of papers like these. [TRACKING.md](../papers/TRACKING.md) records layout repairs on those two converted manuscripts. That record does not mean the system can replace `acmart` or `IEEEtran` for submission.

The [v15 book container](BOOK.md) stores a compiled snapshot, reflow data and page indexes for multiple sizes. The standalone reader can fetch an indexed page without running the author's JS or Sass. Other sizes require the full reflow data and fresh pagination. Building each indexed size also takes a full layout pass. Fast page access tells us little about local reflow at arbitrary sizes.

[ArticleSession](../include/typiset/article_session.hpp) can reuse paragraph measurements and pagination plans after replacement of a compiled paragraph. Submit a recompiled article with `update_document` after structural or numbering changes. Measurements survive for unchanged blocks at the same index or in a shifted suffix, subject to geometry checks during reflow. Font changes clear the cache. Call `clear_cache` to discard measurements and page plans while keeping the article and budget. Stable identity across sizes remains a goal of the [format draft](FORMAT.md). Block offsets alone cannot identify content across revisions.

## 2. Why replacing LaTeX is not the near-term goal

LaTeX’s place in scholarly publishing rests on three facts together.

First, TeX solved mathematical typesetting and repeatable output. Second, the source is plain text and can still be compiled years later. Third, receivers wrote that source into their workflow. arXiv lists TeX/LaTeX first and states that the goal is long-term portability and preservation. If a paper was written in TeX, arXiv asks for the source and does not accept a PDF produced from that source. The stated reason is that the source keeps equation numbers, cross-references, and section structure, while PDF loses those relations. With the source, the archive can keep producing linked PDF, HTML, and later formats.

A study published in November 2026 examined PDF production traces for 1,050,596 arXiv preprints from 1 January 2023 through 30 September 2026. TeX accounted for about 92.85%, office software for about 4.63%, and Typst for 254 papers, about 0.03%. The TeX share rose over that period. The study covers arXiv, not every field. It does show that production traces in that electronic preprint library remain concentrated on TeX.

The public Typst comparison is mainly Martin Haug’s 2022 master’s thesis. It used three documents, Work Sheet, Brochure, and Tome, each written for Typst, pdfTeX, and XeTeX/LuaTeX, and measured the time to produce a PDF again after one edit. Incremental Typst was about 3.4 to 9,895 times as fast as the fastest TeX engine in that measurement. The range describes recompilation after an edit in that setup. It is not a general gap for every document today. The thesis also notes that a clean Typst compile of a very long document can be slower than pdfTeX. The speed comparison did not change which source receivers ask for.

The difficulty of replacing LaTeX is the publication contract, the templates, the coauthors, and the archive. A better layout engine does not by itself remove that layer.

## 3. Which writing burdens have been measured

Several pains came up in the discussion. Their evidential strength differs.

### 3.1 Formatting for submission and resubmission

This is the best-measured item.

LeBlanc and colleagues surveyed 372 researchers in *PLOS ONE* in 2019, from 41 countries, 60% of them in Canada. Respondents reported a median of 14 hours of formatting per manuscript from first submission to acceptance, and 52 hours per person per year. Formatting covered the body, figures, tables, supplements, and references, not writing or scientific revision. The sample was a snowball sample. Field was not recorded, and the authors note that health sciences may be over-represented.

In the same year Clotworthy and colleagues surveyed US biomedical authors and received 203 responses. In that sample, 57.3% of manuscripts were not accepted by the first journal. Among authors who resubmitted, 65% said reformatting alone took one to three days or more, with a day defined as eight hours. 51% said reformatting alone delayed resubmission by more than two weeks, and about 20% by more than three months. Of 96 journals inspected, only 4% allowed a first submission with no journal-specific formatting. The most time-consuming task was re-entering author details, addresses, and disclosures in the submission system; 78% of authors said that took a meaningful amount of time. Most authors said adjusting references took little time. Abstract structure, figure formats, and differing word limits were also common burdens. The paper’s estimate of more than US$1.1 billion a year is an extrapolation from US biomedical authors.

For TyPiSet, switching layout, citation style, and bibliography style from one source matches a measured burden. Changing only reference punctuation leaves the most time-consuming form-filling outside the tool. Content limits, such as abstract length and figure count, need a separate check and report. They are not satisfied merely because the style changed.

### 3.2 Page limits

Duivesteijn, Hess, and Du examined 130 accepted papers from two tracks of ECML PKDD 2019. After removing commands that shrink type, compress spacing, or scale tables, 62 papers exceeded the 16-page limit, 47.7%, by up to about 50%. Of those 62, 49 only ran onto page 17. The authors state that this is one conference.

The study shows that a page limit pushes authors to change the layout. It does not measure whether the deleted material was padding or a key experiment. Reporting the page count and the reason for an overflow under the current style is a supported direction. Deciding which paragraph should be cut is outside that evidence.

### 3.3 Several versions of one study

Brierley and colleagues examined 184 preprint–journal pairs in *PLOS Biology* in 2022. Abstract conclusions changed substantially in 7.2% of non-COVID papers and 17.2% of COVID papers. More than half changed the conclusion only slightly. About 0.5% reversed the previous conclusion. About 23% added or removed substantive figure content. More than 85% had no change in the author list.

A 2023 *JAMA Network Open* comparison of 119 COVID randomized-trial pairs found differences in outcomes, analyses, results, or conclusions in 54.6%. The main conclusion contradicted the preprint in 1.7%.

A 2025 review at the Peer Review Congress pooled 67 studies. Titles, authorship, conflicts of interest, and numerical results changed more often than conclusions. 64% of the studies looked only at health research.

The version problem should therefore be stated as disagreement in numbers, figures, and author metadata, so a reader must know which version is in hand. It should not be stated as conclusions that usually contradict each other.

Computer science also has journal extension of conference papers. Zhang and Jia surveyed computer-science journal editors in 2013. Nearly a quarter would not republish a proceedings paper in ordinary circumstances. Most of the rest required a substantial expansion; when a percentage was named, 30% new content was the most common figure. That produces overlapping conference and journal texts. The pattern should not be copied onto fields where the conference paper is not the primary publication.

### 3.4 Disagreement among figures, tables, and prose

PRISMM-Bench collected inconsistencies flagged in public reviews of ICLR 2025 submissions. The authors report that 17.0% of submissions had at least one reviewer-flagged mismatch among figures, tables, equations, and prose, or inside a figure. To keep problems still visible in the PDF, the sample kept only rejected or withdrawn submissions without a rebuttal. Among 262 manually checked inconsistencies, figure–text mismatches were 24.4% and inconsistencies inside a figure were 24.0%.

In a 2015 reading study, 260 readers examining one clinical-trial report missed 95.3% of the discrepancies. 62% found none.

These studies show that the errors occur and that readers often miss them. They do not show that the errors are common in every paper, or that the cause is a figure made in another program and not written back into the text.

### 3.5 Citation errors and retracted papers

A 2023 scoping review of 105 studies of reference accuracy found an overall error rate of 32.7%. Author names were the most common error.

A citation that does not support the sentence is a separate error. In a 2020 check of 250 random citations in journals such as *Nature* and *Science*, 25% were not fully supported by the cited source. A 2025 synthesis of 46 medical studies, about 32,000 citations, estimated incorrect quotation at 16.9%.

A study of 7,813 retracted papers in PubMed found that only 5.4% of post-retraction citation contexts mentioned the retraction.

A tool can check that every citation key has an entry, that a DOI exists, and that a paper has been retracted. Whether the citation supports the sentence still requires the author to read the source.

### 3.6 Internal contradictions in statistical reports

Nuijten and colleagues used statcheck on papers from eight psychology journals, 1985–2013. Among articles from which NHST results could be read in APA form, 49.6% contained at least one p-value inconsistent with the test statistic and degrees of freedom, and 12.9% contained at least one gross inconsistency that could change significance. statcheck reads a fixed writing style and often misses results in tables.

The GRIM test of Brown and Heathers checks whether a mean of integer data is possible for the stated sample size. Of 260 articles, 71 could be tested, and about half of those contained at least one impossible mean.

These methods check whether a report is internally consistent. They do not decide whether the experiment was done correctly.

### 3.7 Reproducible materials

Stodden, Seiler, and Ma sampled 204 *Science* papers in *PNAS* in 2018. The researchers obtained data and code from 44% of the authors and reproduced the findings for 26%. A policy that asks authors to supply materials after publication, on request, was not enough to ensure reproduction.

## 4. Reasons found online for leaving LaTeX

These reasons come from migration essays, forums, and small studies. They explain why some people try another system. They do not show that most researchers are ready to change submission tools.

Five reasons recur.

- Compilation is slow, and a change means waiting. Hackl’s 77-page notes compiled in 7.8 seconds with Typst, and later edits took about 200 milliseconds. The i-LaTeX paper at CHI 2022 interviewed 11 users; one said a compile took about a minute.
- Source is hard to read, and ordinary features require packages. Migration essays often mention backslashes, delimiters, and the cost of proofreading.
- Errors are hard to locate. Forums and Q&A threads include experienced users who say the reported line is far from the real mistake.
- Installation and font setup are heavy. One thesis author noted that TTF/OTF fonts usually require another engine and awkward configuration.
- Custom layout is costly. A long-time user said layouts that leave the predefined class are easier in the newer system, while submission stayed in LaTeX.

Knauff and Nejasmic compared 40 researchers writing academic text in Word or LaTeX in *PLOS ONE* in 2014. LaTeX users were slower and made more errors. The same study found that LaTeX users more often said they enjoyed the software. The study compares Word and LaTeX. It is not evidence that users have moved to Typst.

In the same discussions, many people changed tools only for notes, slides, CVs, and lecture notes. Submission stayed in LaTeX. For TyPiSet, compile speed and syntax are reasons to try the system. The source a receiver demands is the reason a paper stays where it is.

## 5. What each path actually solves

### 5.1 LaTeX export

LaTeX export lowers the risk of trying the system. The author can still hand over the source a receiver asks for. It does not by itself make the system more widely used.

A useful export emits the journal’s document class, compiles in that venue’s TeX setup, and keeps headings, equations, labels, citations, and bibliography keys. TyPiSet features with no counterpart, such as reflow by width, custom packages, and some styles, should be listed. A `.tex` file that merely compiles, after the structure has been lost, still leaves the author to rebuild the submission template by hand.

### 5.2 A new publication medium

An online conference, or writing shared by people and models, becomes a new contract only when the official manuscript is the structured document. If review uses a PDF and acceptance still requires LaTeX source, the medium has not changed.

If a venue is willing to change the rule, the official record should keep the source, the compiler version, and a PDF snapshot. Review comments should attach to stable identifiers for sections, equations, and figures. Citations should point to a version and a content identifier. A page number is valid only inside one layout. The TyPiSet format draft already requires figure numbers and citation targets to survive reflow. HTML and EPUB remain goals.

This path fits venues that can set their own rules. It does not replace compatibility with an external journal contract.

### 5.3 Citing data from the prose

Figures can already read a table. The bar and line charts in `examples/methods.md` use `from #runs`. Numbers in the prose are still typed by hand. When the table changes, the figure updates, and an old claim in the sentence may remain.

Reproducible reporting already uses a similar device. knitr and R Markdown can insert a computed value into a sentence. After the next compile, the number in the prose updates with the data.

If TyPiSet adds this, prose should cite a named data cell, such as one row and column of a table, or a separately named result. A missing reference, a non-numeric cell, or one name bound to several values should fail the compile. Display format should be fixed. Rows and columns should be found by name, not by position. `.typs` and PDF should store the expanded values. The compile report should list which sentences changed, so the author can check whether claims such as “doubled” or “higher” are still true. Replacing the number does not rewrite the sentence.

## 6. Recommendations for scientific manuscripts

Use one manuscript to test these workflows. Other reading features can proceed independently.

### 6.1 Start with a checkable source

The compiler should reject undefined citations, duplicate bibliography keys, broken figure and table numbering, and duplicate anchors. TyPiSet already rejects undefined citations, duplicate bibliography keys, and duplicate or undefined equation labels and footnotes. The next step is a report the author can read, plus the target journal’s limits on words, figures, tables, and pages.

Result numbers in the prose should cite data cells. Tables, figures, and sentences should share one value.

Bibliography checks can start with three decidable facts: whether the entry fields are complete, whether the DOI exists, and whether the paper has been retracted. The author decides whether to drop a retracted source, replace it, or state that it was retracted.

### 6.2 One source for resubmission

The body keeps structure. Layout and house style belong to the stylesheet. Resubmission changes the stylesheet, recompiles, and separately reports content that is still over a limit.

Acceptance should use one source manuscript under two real rule sets, for example the existing ACM and IEEE comparison styles. The check covers citation style, bibliography style, the anonymous version, the final version, and the overflow report. Two different papers, each with its own style, do not show that one manuscript can be resubmitted.

The anonymous version needs a check of PDF metadata, file names, acknowledgements, and funding text. Removing author names from the body is not enough for blind review.

### 6.3 Make layout a declarable constraint

Authors should be able to require that a figure stay near its first citation, that a heading not sit alone at the bottom of a page, that a table header repeat across pages, and that a wide figure not scramble reading order. When a constraint cannot be met, the report should name the constraint that failed.

A declared size keeps the print layout. Other widths reflow. Figure numbers, equation numbers, and citation targets stay the same. HTML export keeps headings, equations, citations, and reading order.

Measure the paragraphs and page plans recomputed after an edit and compare every page with a fresh layout. Pin fonts, shaping rules and reference layouts for reproducibility.

### 6.4 Put errors back on the source

An equation that is too wide, a table that does not fit a column, a missing glyph, and a missing citation target should name the source location and distinguish a content error from a width that is too small. The author should not have to search between the PDF and the source.

### 6.5 Keep compatibility after the main path

Import of an old manuscript should keep the prose, equations, citations, and figures, and list what the system does not yet support. The LaTeX conversion scripts in the repository currently serve the two comparison papers. They are not yet a general import an author can run.

LaTeX export, as a submission fallback, belongs after style switching and the check report. The exported files must be compilable and editable in the receiver’s workflow.

A new-medium trial belongs in a small setting that can prescribe the format. The trial needs reading, annotation, and citation by content identifier. A new PDF generator alone gives coauthors no reason to leave the source they already share.

## 7. Manuscript acceptance checks

Each item should be judged by an observable result.

| Direction | Acceptance |
| --- | --- |
| Source checks | Missing citations, broken numbering, retracted references, and page overflow are located in the source |
| Data citations | After one cited table value changes and the document is recompiled, prose, table, and figure agree; a changed comparison is reported |
| Resubmission | One source under two journal styles produces citations, references, anonymity, and layout for the target rules, and lists remaining overflows |
| Reflow | The declared print size matches the author layout; citation targets stay the same at another width |
| Local update | After one edit in a long document, the relaid range and the time are measured |
| Import | After one real LaTeX paper is imported, prose, equations, citations, and figures remain, and unsupported items are listed |
| LaTeX export | Accepted only for a named document class; content that cannot be represented appears in the report |

## 8. Limits of the evidence

- The arXiv production study covers preprints in that library, not all papers.
- The two 2019 formatting surveys are self-reported time. One sample leans toward Canada; the other covers only US biomedical authors.
- The page-limit study covers one ECML PKDD meeting.
- Preprint–journal comparisons are mostly biomedical and health research.
- The 17% figure from PRISMM-Bench comes from rejected or withdrawn ICLR submissions without a rebuttal.
- Reasons for leaving LaTeX come mainly from personal essays and forums, without a cross-field sample.
- The speed ratios in the Typst thesis belong to that 2022 measurement. They are not a performance promise for the current system.

Within those limits, several points still hold. Replacement of LaTeX is constrained by the publication contract. Formatting for submission has a documented time cost. Page limits, multiple versions, citations, and reproducible materials each have partial evidence. TyPiSet should first address these checkable, measurable parts, and only then widen to a new submission medium.

## 9. Where the engine fits in publishing

[Typst](https://typst.app/docs/reference/data-loading/csv/) can read named columns, compute values and run [assertions](https://typst.app/docs/reference/foundations/assert/). [R Markdown](https://rmarkdown.rstudio.com/lesson-4.html) and [Quarto](https://quarto.org/docs/computations/inline-code.html) can put computed results in prose. Quarto can also [invoke Typst](https://quarto.org/docs/output-formats/typst.html). Synchronizing numbers as proposed in §5.3 is useful but offers little reason to switch tools on its own.

Test a Quarto integration through Pandoc. In the batch selection example in [methods.md](../examples/methods.md), the upstream computation would choose the fastest configuration within budget. The typesetter would retain links from that result to the table row, plotted point, sentence and budget. If the input contains only the rendered number “32”, mark its origin unknown. Full dependencies require upstream metadata.

### 9.1 What free placement and flowing text share

A magazine needs a composed opening, a textbook needs a problem beside its diagram, a bilingual book needs aligned translations, and a manual reuses procedures across models. Even two identical columns can mean different things. A novel continues into the second column. In a bilingual book the two texts advance independently until a synchronization point.

| System | Existing mechanism | Lesson for TyPiSet |
| --- | --- | --- |
| [InDesign](https://helpx.adobe.com/indesign/desktop/add-and-manage-text/add-and-import-text/thread-text-frames.html) | Threaded frames carry one story. [Smart Text Reflow](https://helpx.adobe.com/indesign/desktop/add-and-manage-text/add-and-import-text/set-up-smart-text-reflow.html) can add pages | Let designers place special frames and automate the rest |
| [Founder Bookmaker 2008 guide](https://www.founderfx.cn/resources/support/方正书版2008-210使用指南.pdf#page=232), printed pp. 218–223 | Columns (FL), parallel texts (DZ), regions (FQ) and continuation limits (LQ) | Distinguish continuation from parallel reading. Limit which passages may overtake a deferred figure |
| [XSL-FO flow maps](https://www.w3.org/TR/xsl11/#fo_flow-map) and [Antenna House float extensions](https://www.antenna.co.jp/AHF/help/en/ahf-float.html) | Flows map to regions. Floats have reference frames and movement policies | Separate the anchor, occupied space and what moves with an object when space runs out |

[Adaptive grid-based layout](https://www.microsoft.com/en-us/research/publication/adaptive-grid-based-document-layout/) explored constrained templates for changing spaces. TyPiSet could choose among valid candidates using title length, image aspect ratios and text volume. At the same width, a long headline with a portrait and a story with three landscape images may need different arrangements.

### 9.2 Consequences for the current typesetter

[DocumentIR](../include/typiset/typiset.hpp) currently has one primary reading sequence. The [article path](../src/typeset.cpp) typically selects a full or column width, builds line boxes and then paginates. Moving those lines from a wide frame into a narrow one would preserve the wrong breaks. Test three changes in order.

1. Represent columns and hand-placed frames as regions. Templates create regions and each flow keeps its own cursor. Headers repeat while body text advances. Keep paragraph breaking and caching for constant widths.
2. Resume at a legal text break when width changes, retaining shaping and paragraph state. Query free intervals over the full line height for wrapping. Start with fixed rectangles, then let anchored objects affect following text. Bound backtracking and report the object and failed constraints if even an empty region cannot fit it.
3. Map each fragment to a source range, region and coordinates. Check geometry, cursors, pending floats and footnotes before reusing a [pagination plan](../src/pagination_memo.hpp). Compile templates and constraints into data the reader can interpret and retain the designated print layout.

## 10. What should stay visible on screen?

Continuous scrolling removes the paper height limit, but the reader still sees only one viewport. A blog may need just one clear column. When a paragraph explains line 43, readers may have to scroll repeatedly to find it. A wide view can keep code beside the explanation. A narrow view can offer an excerpt at the paragraph. Let readers dismiss the aid, pin a figure or change type size and pagination without losing the sentence.

- [Readium locators](https://readium.org/technical/r2-locator-architecture/) combine resource, location and textual context. [Browser scroll anchoring](https://developer.mozilla.org/en-US/docs/Web/CSS/Guides/Scroll_anchoring) compensates for layout changes above the viewport. Retain both a semantic position and a viewport offset across scrolling and paging. Cache boundaries should stay invisible in continuous mode.
- [Fluid Documents](https://cdn.aaai.org/Symposia/Spring/2000/SS-00-04/SS00-04-028.pdf) explored making temporary room for annotations. [Idyll](https://idyll-lang.org/docs/components) and the Quarto extension [Closeread](https://closeread.dev/gallery/demos/highlighting/) support authored coordination of text, graphics and code. Test how far ordinary references alone can take this. Keep the original sequence when the relationship is uncertain.
- A [meta-analysis of spatial contiguity](https://eric.ed.gov/?id=EJ1186641) found Hedges’ g = 0.63 for integrated presentation across 58 independent comparisons and 2,426 participants. This supports testing proximity but cannot establish that a sticky sidebar always helps. [ScholarPhi](https://people.ischool.berkeley.edu/~hearst/papers/scholarphi_chi2021.pdf) sped up lookup tasks yet documented errors when readers took a partial list of definitions as exhaustive.

## 11. Reorganizing material across chapters and documents

A reader who knows CUDA asks how to optimize matrix multiplication on another GPU. The material may span a shared memory chapter, an instruction reference, sample code and a separate benchmark. Start with prerequisites, place instructions beside examples, then compare results. Each passage opens in its original context. Readers could save this path and revisit it with a different set of devices.

### 11.1 Who selects and orders the material?

| Approach and precedent | Demonstrated capability | Decisions still left to people |
| --- | --- | --- |
| [Xanadu](https://xanadu.com/XUarchive/ACMpiece/XuDation-D18.html) and [Org-transclusion](https://github.com/nobiot/org-transclusion) | Transclusion displays source material elsewhere by reference while retaining its origin | An editor chooses the passages. A reference alone cannot establish completeness |
| [TiddlyWiki](https://tiddlywiki.com/static/Introduction%2520to%2520Lists.html) and [DITA](https://docs.oasis-open.org/dita/dita/v1.3/os/part1-base/dita-v1.3-os-part1-base.pdf) | Filter entries dynamically or assemble publications using topic maps, conditions and content references | Someone defines the units, queries, order or product profiles |
| Adaptive hypermedia in [AHA!](https://www.de-bra.nl/ah2002.pdf) and [DCG](https://www.contrib.andrew.cmu.edu/~plb/AIED97_workshop/Vassileva/Vassileva.html) | AHA! adapts fragments and navigation. DCG plans and revises courses from goals and prior knowledge | Authors model concepts, dependencies and teaching materials |
| [Wikibook-Bot](https://arxiv.org/abs/1812.10937) and [Synergi](https://arxiv.org/abs/2308.07517) | Select, cluster and sequence articles, or organize research threads with citation graphs and language models | Readers can refine threads. Article ordering cannot ensure a passage retains its meaning |
| [SciDaSynth](https://arxiv.org/abs/2404.13765) and [Elicit](https://support.elicit.com/en/articles/14758162-create-and-save-columns-in-elicit) | Extract fields across papers into tables. SciDaSynth also handles figures and supports validation | Readers still check units, conditions, conflicting values and gaps |
| [Learn Your Way](https://research.google/blog/learn-your-way-reimagining-textbooks-with-generative-ai/) | Personalizes and augments textbooks. The team reports an 11 percentage point retention advantage in a 60-student trial | The trial cannot isolate rewriting, interaction and layout. Readers need to distinguish generated material from original text |

A [review of hypertext reading](https://www.sciencedirect.com/science/article/abs/pii/S0747563205000658) links navigation decisions to cognitive load. Complex graphical overviews did not reliably improve learning. A network of relationships can yield a simple linear path. Use parallel views for product comparisons, a timeline for corrections in a forum, or prerequisites for study. Always offer the author's original order.

### 11.2 Separate content selection from spatial layout

Test a view layer between compiled content and layout. One view can appear sequentially on a phone, side by side on a desktop or paginated for print. Changing screen width should preserve the evidence set.

1. **Locate.** Record document, revision, object, text range and surrounding text. Keep captions, units and original numbers. Give each occurrence its own position so annotations can distinguish repeated passages.
2. **Select and expand.** Start with tags, references and explicit filters. Distinguish required conditions, recommended explanations and optional material. Deduplicate dependencies by source and detect cycles. Flag unknown comparability and retain conflicting values and qualifications.
3. **Compose.** Readers may edit groups, order and scope. An optional model can suggest queries, relationships and paths. Keep an inspectable plan and distinguish original passages, inferred links and generated explanations. Replay saved plans offline with local sources. Show gaps when sources are missing or inaccessible.
4. **Update.** Rerun dynamic views and report additions, changes and broken references. Flag ambiguous matches across revisions for review. Pin revisions and selections in archived snapshots and retain the material needed for reproduction where redistribution is allowed. Store personal annotations, expansion state and progress separately.

## 12. What should the first experiment establish?

Use the same GPU material on architecture, memory, instructions, programming and benchmarks as one five-chapter Markdown file and as five separate documents. Start with ordinary headings, links, figures, tables and code. Then annotate prerequisites and explanatory links, recording the time required. Add model suggestions last so each contribution can be measured separately.

| Task | Comparison and acceptance |
| --- | --- |
| Find the shared memory definition, instruction and example | Compare against contents plus full-text search. Score required passage recall, false selections, duplicates and successful returns against a reviewed list |
| Judge whether two throughput results are comparable | Vary precision or timing scope, then remove a condition. Compare a single column and a generated report with citations. Record accuracy, time and missed qualifications |
| Compare desktop, scrolling phone and print views | Hold selections fixed. Check for lost or unintended duplicate text, code, equations and figures. Measure anchor drift, backtracking and reflow time |
| Edit a paragraph, delete a figure and insert duplicate text | Dynamic views report changes and ambiguity. Snapshots retain the original. Compare incremental output with full layout and record time and peak memory |

**Judge success by whether readers can complete tasks accurately and verify the sources.** Scrolling and simultaneous visibility help explain results. If greater visibility increases errors, disable automatic rearrangement by default and keep manual pinning and source navigation. This review draws on published material and source inspection. The common-document experiment has yet to run and uniqueness remains unproven.

## References

- arXiv submission guidelines: <https://info.arxiv.org/help/submit/index.html>
- Why arXiv asks for TeX source: <https://info.arxiv.org/help/faq/whytex.html>
- Corbi, Palau Aloy, and Domínguez-Reyes, Document Production in Scientific Preprints, *Publishing Research Quarterly*, 2026
- Haug, Fast Typesetting with Incremental Compilation, master’s thesis, 2022
- LeBlanc et al., Scientific sinkhole: The pernicious price of formatting, *PLOS ONE*, 2019
- Clotworthy et al., The high resource impact of reformatting requirements for scientific papers, *PLOS ONE*, 2019
- Duivesteijn, Hess, and Du, How to cheat the page limit, *WIREs Data Mining and Knowledge Discovery*, 2020
- Brierley et al., Tracking changes between preprint posting and journal publication during a pandemic, *PLOS Biology*, 2022
- Comparison of COVID-19 randomized-trial preprints and journal articles, *JAMA Network Open*, 2023
- Malički, Differences Between Manuscript Versions, Peer Review Congress, 2025
- Zhang and Jia, Republication of conference papers in journals?, *Learned Publishing*, 2013
- PRISMM-Bench, figure and text inconsistencies in ICLR 2025 reviews, 2025
- 260-reader study of discrepancies in a clinical-trial report, 2015
- Scoping review of reference accuracy, 2023
- Quotation support in general science journals, *Proceedings of the Royal Society A*, 2020
- Systematic reviews of quotation accuracy in medicine, 2015 and 2025
- Citation contexts of retracted papers in PubMed, 2022
- Nuijten et al., statistical reporting errors in psychology, *Behavior Research Methods*, 2016
- Brown and Heathers, The GRIM Test, 2017
- Stodden, Seiler, and Ma, Journal policy effectiveness for computational reproducibility, *PNAS*, 2018
- Knauff and Nejasmic, Word versus LaTeX efficiency, *PLOS ONE*, 2014
- Gobert and Beaudouin-Lafon, i-LaTeX, CHI 2022
