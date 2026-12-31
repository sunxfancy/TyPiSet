@import figures
@import tables
@import listings
@article

# TyPiSet: A Semantic Document Compiler for Reflowable Research Papers
@author TyPiSet Project
@affiliation Open source research typesetting project
@abstract TyPiSet compiles a semantic Markdown manuscript into a portable document that can be laid out for more than one page size. A publisher may specify an exact print profile while a reader can request a narrower layout from the same compiled source. This paper describes the source language, compilation pipeline, page model, font handling, PDF output, and current limits of the prototype. A compact example exercises equations, figures, tables, code listings, citations, and cross-references. The aim is to make both the authoring workflow and the resulting document inspectable.
@keywords document engineering, academic publishing, responsive layout, PDF, typography

<concepts><label>CCS Concepts.</label> Applied computing: Document management and text processing.</concepts>

## Introduction {#intro}

Research papers are normally distributed as fixed pages. Fixed pages are useful for citation, review and print, but a page designed for a desk monitor can be awkward on a small screen. Reflow addresses the change in available width. The challenge is to preserve the reading order and the meaning of academic elements while altering line breaks, columns and page boundaries. TyPiSet treats this as a document compilation problem rather than a screenshot scaling problem.

An author writes a structured source document, optionally provides a style sheet and a build script, and compiles these inputs into a `.typs` file. The compiled file contains semantic blocks and the information needed by a standalone reader to construct a page layout. An exact page profile can reproduce a journal-sized layout; other target sizes can use a fallback. The same manuscript can therefore be exported at A4 and at a narrow reading size without rewriting its content.

The prototype is implemented in C++20. It currently focuses on PDF output and a single-file authoring workflow. It supports article metadata, sections, mathematical expressions, tables, images, code, references and several specialized academic commands. The design does not claim to implement the full CommonMark or LaTeX languages. Its value is a defined path from a compact semantic manuscript to repeatable page output.

## Authoring model {#authoring}

### A readable source

TyPiSet Markdown uses ordinary headings and paragraphs for the main narrative. An article begins with `@article`; metadata commands provide the title's authors, affiliations, abstract and keywords. Sections use Markdown heading levels, while specialized commands represent elements whose structure should survive reflow. This separation lets the compiler distinguish a figure from the paragraph that introduces it and a reference from text that merely resembles a citation.

For example, the same source can contain a display equation, a labeled table and a code listing. The visible content of those elements stays in the source file. Their numbering and placement are resolved by the compiler and layout engine. The author can point to an element with an anchor such as `[#pipeline]`, keeping the reference meaningful when its page number changes. Bibliographic entries can be written in the manuscript or supplied through a BibTeX file.

### Profiles and style

A page profile specifies dimensions, margins, column count and body size. The exact profile is selected when the requested output dimensions match it. A fallback provides a layout for other dimensions. Style sheets can express profile values and element rules with a supported subset of Sass and document properties. This keeps publication decisions near the document, rather than baking a single page geometry into every paragraph.

A two-column A4 page and a narrow one-column page are different presentations of the same content. The output format is independent of that choice: both can be PDF. This distinction matters because readers often need a printable artifact and a screen-friendly artifact from the same paper. The print version can retain the journal's columns, while the reading version can increase the effective text measure by removing the second column.

@table #profiles Two output profiles for one compiled document
  widths: 2*, 2*, 2*
  Property | Print | Narrow reader
  Width | 595 pt | 280 pt
  Height | 842 pt | 540 pt
  Columns | 2 | 1
  Output | PDF | PDF

The values in [#profiles] illustrate the separation between manuscript and page. The narrow output is a separate layout calculation, not a cropped region of the A4 PDF. Line breaks and page breaks may change, but the section sequence, references and embedded content come from the same compiled document.

## Compilation pipeline {#pipeline}

### From source to portable document

Compilation begins by parsing the manuscript and any selected style and script inputs. The compiler recognizes semantic blocks, assigns identifiers and gathers resources such as images and font data. It validates page configuration before writing a `.typs` file. The file stores enough information for a reader to decode the document and lay it out without rerunning the author's build script. This is useful when a publisher distributes a compiled paper to readers who do not have the source project.

The standalone reader decodes the file, selects a target profile, computes layout and writes PDF. The layout engine handles line wrapping, columns and page breaks. Math is retained as vector geometry; raster image resources are included in the document. Fonts supplied at compilation are subset so the output can use the intended glyphs without assuming that the reader has the author's fonts installed. The result is a portable artifact whose appearance is tied to its compiled content.

:::code #commands Compile once, export twice
typiset build paper.md paper.typs
typiset export paper.typs a4.pdf --target 595x842
typiset export paper.typs phone.pdf --target 280x540
:::

The two export calls in [#commands] read the same intermediate file. Authors can change the targets without rebuilding the manuscript, provided the compiled document already contains the required styles and resources. This is the practical advantage of keeping compilation and page layout as separate stages.

### Stable structure across layouts

The layout engine may move an element to another page when the target width changes. Its semantic identity does not change. A figure remains a figure with its caption, and a citation remains attached to its bibliography entry. This is especially important for papers with many internal references: a reference based on a manual page number becomes stale after reflow, whereas a reference based on a stable anchor can be resolved anew for each layout.

The distinction can be expressed as a simple relationship. Let $D$ be the compiled document and $T$ a target geometry. The page result is produced by layout followed by PDF export:

$$
P_T = \operatorname{PDF}(\operatorname{Layout}(D,T)).
$$

Changing $T$ changes the resulting pages, not the source document $D$. This model makes it possible to test a single manuscript at multiple sizes and to compare its semantic content across outputs. The page counts need not match because line lengths and columns change.

## Academic content {#content}

### Mathematics and cross-references

Inline and display math can be placed alongside ordinary prose. Display expressions can receive labels and be referenced later. TyPiSet uses the embedded MicroTeX core to turn supported TeX notation into vector paths. Because the vector geometry is stored with the compiled document, the reader can draw the expression without loading an external TeX runtime. Wide expressions may use saved break opportunities on a narrow target.

The previous equation summarizes the pipeline, but a real research paper might use the same mechanism for a model, a proof or a measurement. The important property for a reflowable document is that the equation remains an object with its own geometry and reference identity. It must not be treated as a long, unbreakable sequence of ordinary words. The implementation supports a useful subset of TeX math; unsupported macros should be simplified or rendered through another supported form.

### Figures, tables and code

Images, tables and code listings are common stress tests for pagination. A table should retain the association between its caption and rows. A code listing should keep its indentation and line order. A figure should scale within its available width while preserving its aspect ratio. These are content rules as well as layout rules: a technically valid PDF can still be difficult to read if the caption is separated from its element or the text becomes too small.

@figure #sample A sample figure demonstrating image inclusion and caption placement
  profile.png | width=90% | caption=bottom

The image in [#sample] is an illustrative asset supplied with the project examples. The figure here demonstrates the document pipeline; it is not an empirical evaluation of TyPiSet. It provides a concrete resource for checking that image decoding, placement, numbering and PDF output work together on the A4 page. A narrow export can place the same image at a different width while retaining the caption and reference.

A table such as [#profiles] also demonstrates that the logical content of cells can be reused at another page size. A production paper may include wider tables, merged cells or larger images, which require additional layout decisions. The prototype implements a defined subset of these structures. Authors should inspect both output sizes, especially when an element approaches the width of a column.

### Citations and bibliography

A research paper needs stable source references. TyPiSet can resolve in-text citations against declared bibliography entries and order references for the selected citation style. The source language also has anchors for internal objects, so references to figures and tables do not depend on their final page position. These two kinds of references serve different purposes: a citation identifies external work, while an anchor points to a part of the current document.

Document preparation has long balanced structured input and precise output [@knuth]. Modern Markdown authoring favors compact source text [@gruber], while academic publishing still requires predictable pages. TyPiSet combines a concise source form with an explicit layout stage. The system remains a prototype, so the manuscript and PDF should be reviewed together before distribution.

## Typography and portability {#typography}

### Text shaping

Correct line breaking depends on more than counting characters. Glyph widths, script direction, combining marks and font selection all affect where a line can break. TyPiSet uses HarfBuzz for OpenType shaping and a bidirectional text engine for mixed-direction paragraphs. Font fallback tries to keep a grapheme cluster together when a primary face lacks a needed glyph. These steps let the layout engine work with measured text rather than a rough character-width approximation.

The system can subset TrueType and supported OpenType CFF outlines into the compiled document. It stores glyph information so a standalone reader can lay out and export without accessing the author's installed source font files. PDF text mappings support extraction of ordinary text. Some complex scripts and math may still behave differently among PDF extractors, and the set of supported Unicode behavior is not complete. These limits are documented for authors who depend on precise extraction or unusual glyphs.

### Repeatability

An exact page profile helps reproduce page geometry. It does not by itself guarantee identical output across every toolchain and version. Fonts, shaping versions and layout rules can affect line breaks. TyPiSet therefore treats the compiled document as the central artifact and keeps dependencies pinned in the build configuration. Regression tests compare output behavior for representative examples. For a publication workflow, reviewers should also compare final pages visually at the intended size.

A useful check is to export one compiled document twice at the same target and compare the results. Another check exports at a second size and verifies that all expected sections and references remain available. These checks address different risks. Identical bytes at one size indicate determinism under that build, while content checks at another size indicate that reflow did not drop material. Neither substitutes for reading the paper, but both make errors easier to detect.

## Scope and future work {#scope}

TyPiSet is currently an experimental document compiler and PDF backend. It does not provide a complete browser-like reader, arbitrary LaTeX packages or every feature of CSS and CommonMark. The `.typs` binary format is still experimental. Authors can use the current prototype to prepare and export examples, but should keep the original manuscript and build inputs for future recompilation.

Planned work includes a more interactive reader, additional output formats such as HTML and EPUB, and more efficient relayout for long documents. These goals follow from the same underlying model: keep the source semantic, keep the compiled artifact portable, and defer page geometry until a reader or publisher selects a target. A successful extension should preserve the ability to inspect the same paper at several sizes without silently changing its content.


## Evaluation workflow {#evaluation}

### Checking page output

A demonstration document should be reviewed as a complete paper, not only as a successful command-line invocation. First, inspect the title area and metadata. The title, author, abstract and keywords must be legible and should not collide with the first section. Next, inspect each page transition. A heading should introduce text nearby, a figure should remain associated with its caption, and a table should not be reduced to an unreadable size. These checks are particularly important for two-column layouts, where the remaining vertical space in a column may be too small for a composite element.

The PDF should then be checked for text extraction. The output may look correct while its searchable text is incomplete or in an unexpected order. Extract the text from each page and confirm that the introduction, methods, conclusion and references are present. For documents with complex scripts or bidirectional passages, this check should use the same PDF reader that the intended audience will use when possible. A paper intended for accessibility also needs human review of its reading order and descriptions of non-text content.

Finally, export at a second page size. The narrow version can reveal content that was relying on the wide column measure. A long equation may need a break opportunity; a table may need a different presentation; a code line may need wrapping or a smaller font. The goal is to preserve the argument, not to force every element to occupy the same coordinates. The examples in this repository provide several such pairs so that a change to the layout engine can be checked against realistic document structures.

### Checking the source workflow

Reproducibility begins with source files that can be built by another developer. The manuscript should name its required images and styles explicitly. The build command should state the input Markdown and optional style file, while the export command should state the target size. If a document depends on local fonts, their permitted distribution and file paths need to be documented. A compiled `.typs` file can remove that runtime dependency for readers, but it does not remove the author's responsibility to preserve the source materials used to create it.

The intermediate file also allows a useful separation of tests. Compiler tests can check that invalid source is rejected and that expected semantic objects are serialized. Reader tests can check that a valid compiled file is decoded, laid out and exported. End-to-end tests can run both stages and compare extracted content. Keeping these tests separate makes failures easier to locate. It also reflects the product architecture: compilation and reading are related operations with distinct inputs and responsibilities.

### Interpreting the demonstration

This paper is a feature demonstration, not a benchmark claiming superiority over other publishing systems. It exercises a conventional academic narrative, metadata, mathematics, a figure, a table, code and references within a standard A4 page. The result shows that these elements can pass through the current compiler and PDF backend together. It does not establish that every language, font, journal template or complex table will produce publication-ready output. Such claims require broader test documents and independent review.

The useful question for this example is whether the generated pages accurately represent the source and remain readable. The table values in [#profiles] should agree with the described targets. The commands in [#commands] should match the actual command-line interface. The cross-references should resolve to the intended objects, and the bibliography should appear once. If those checks pass, the demonstration supports the narrower claim that the prototype can compile and lay out this paper. The surrounding documentation describes additional supported features and their limits.


## Current limits and review criteria

The present compiler is designed around a controlled set of document structures. It does not accept arbitrary LaTeX packages, and its Sass support is a compatibility subset rather than a full implementation of modern CSS. Complex tables, highly customized floats and unusual typography can require a simpler source representation. These constraints are relevant when choosing a manuscript for publication. A successful build confirms that the source was accepted; it does not prove that every page meets a journal's visual standard.

For this example, a reviewer should check three concrete points. The table in [#profiles] should fit at a readable size without splitting labels into fragments. The commands in [#commands] should retain their order and remain associated with the listing caption. The image in [#sample] should keep its aspect ratio and sit near its caption. These checks exercise three distinct composite elements and expose different layout faults. They also provide more useful feedback than an overall judgment that the PDF looks crowded.

Text rhythm needs its own review. Body size, line height, paragraph spacing and heading spacing should form a consistent hierarchy across all pages. Dense columns make the paper tiring to read, while large gaps between related paragraphs can obscure the argument. This specimen uses a moderate two-column measure and gives paragraphs a small amount of separation. The final page is allowed to end naturally after the references; forcing equal column heights by stretching text would damage the spacing established elsewhere.

The same review should be repeated after changing the source or style sheet. A small edit near the start of the manuscript can move a figure or heading several pages later. Automated tests can confirm that no content disappears, but the final layout still benefits from visual inspection. The purpose of this example is to make that inspection practical: it is short enough to read completely and varied enough to reveal common problems in the PDF pipeline.

## Conclusion

TyPiSet separates a research manuscript from a particular page size. Its compiler packages semantic content and resources; its layout engine turns that document into pages for a specified target. The prototype already exercises many routine academic elements, including equations, figures, tables, code and citations. The two-column A4 paper in this example is one presentation of the source. Its principal claim is practical: a paper can be compiled once and laid out again when the reading surface changes.

@ref knuth Donald E. Knuth. 1984. The TeXbook. Addison-Wesley, Reading, MA, USA.
@ref gruber John Gruber. 2004. Markdown. Daring Fireball.
