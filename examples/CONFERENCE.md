# Conference papers

[简体中文](CONFERENCE.zh-CN.md) · [All examples](README.md)

Use these working papers to draft and inspect a manuscript. Follow the specific venue's current instructions for submission. Authors, affiliations and data are illustrative.

| Template | Paper | What to inspect |
|---|---|---|
| [IEEE conference](ieee.scss) | [Sizing a Sensor Buffer](ieee.md) | Numbered equations and linked proof, algorithm, table and chart sharing one dataset |
| [ACM sigconf](acm.scss) | [Preserving a Narrow Peak](acm.md) | CCS and citation blocks, a Python listing, cropped panels, equation and results |

## Start a new paper

Use the full compiler. Substitute `acm` for `ieee` to start an ACM project. Choose a new directory. The compiler includes editable manuscript and style files, a review script and Git ignores for generated files.

~~~sh
typiset init ieee my-paper
cd my-paper
typiset build paper.md paper.typs --style paper.scss
typiset export paper.typs paper.pdf --target 612x792 --format pdf
~~~

For review add `--script review.js` and write to `review.typs`. Replace citations, contacts and publication details. Give each author an `@author` line followed by `@affiliation` lines for institution and email. Groups share a row when columns are wide enough and stack on narrow screens. A stacked byline moves to the next page with its affiliations and email if the group fits on a fresh page and has no forced breaks. Put all groups before the abstract and keywords.

To link a name to an ORCID record, write `@author [Name](https://orcid.org/0000-0002-1825-0097)` using your own iD. The compiler checks the hyphens and final checksum digit (including uppercase X) offline. This does not verify ownership. The PDF author field contains the name only. The review script removes the linked byline.

## Build once, inspect several sizes

Run from the repository root with `typiset` on PATH. Keep generated files outside version control.

~~~sh
typiset build examples/ieee.md ieee.typs --style examples/ieee.scss
typiset build examples/acm.md acm.typs --style examples/acm.scss
typiset export ieee.typs ieee-letter.pdf --target 612x792 --format pdf
typiset export acm.typs acm-letter.pdf --target 612x792 --format pdf
typiset export acm.typs acm-reading.pdf --target 540x720 --format pdf
typiset export ieee.typs ieee-phone.pdf --target 280x540 --format pdf
~~~

Both templates declare US Letter (612×792 pt) and A4 (595×842 pt) with two columns, plus a single-column reading layout (280×540 pt). ACM also declares a wider single-column proof (540×720 pt). The proof retains author identities unless explicitly anonymized.

## Adapt the source

Copy a paper and change the manuscript path in the build command. Keep the SCSS files alongside [the shared partial](_conference.scss). Image paths are relative to the manuscript, so also copy [profile.png](profile.png) when moving the ACM example. This minimal source works with either stylesheet.

~~~md
@import tables
@article

# Selecting a Buffer
@author Ada Example
@affiliation Example University
@abstract We calculate a safe record count.
@keywords queues, scheduling

## Method {#method}
For a sample period $T$, see [#sizes] and [@queue].

@table #sizes Queue capacity
  Period | Records
  5 ms   | 24
  10 ms  | 12

@ref queue J.-Y. Le Boudec and P. Thiran. Network Calculus. Springer, 2001.
~~~

For a simple equal-width table, paste Markdown directly without an import. The `table` selector supports target-specific font size, floats and column spans. Long tables repeat their header at column and page breaks. Use `@table` for captions, references or custom widths.

Use `:---` for left, `:---:` for center and `---:` for right alignment. Each column keeps its alignment in repeated headers and wrapped cells. Use at least three hyphens.

Write `A\|B` for a literal bar in a cell. Inline math such as `$|x|$` or `\(P(A|B)\)` keeps its bars without Markdown escaping.

~~~md
| Period | Records |
| :--- | ---: |
| 5 ms | 24 |
| 10 ms | 12 |
~~~

1. Keep imports before `@article`. Use one title, followed by the author, affiliation, abstract and keyword fields. Replace the contact addresses and repeat affiliation lines as needed.
2. Keep identifiers stable across edits. Add section IDs with `{#method}` and cite package objects with `[#sizes]`. The example references use numeric citations in first-use order. Use [the citation example](citations.md) for BibTeX.
3. Adjust the numeric parameters in the opening `@use` for body size, Letter margin, title size and indent. Set page profiles in the shared partial. Avoid duplicating the same dimensions in manuscript `@page` directives.
4. For ACM replace the `concepts` element with terms selected from the [ACM Computing Classification System](https://www.acm.org/publications/class-2012) and update `publication` with the assigned publication data. Check both the byline and the self-citation block before anonymous review.

## Numbered equations

In standalone display math, `%` starts a comment through the end of that line. Use `\%` for a printed percent sign. Comments do not reserve equation numbers.

Spaces around the key and before the opening brace are optional, as in `\eqref { energy }`. Inside a display, the argument of `\label` can start on the next line. Keys cannot contain whitespace.

Labelled displays and `@align` rows share one sequence in source order. Unlabelled displays do not consume numbers. Use `\eqref{delta}` for a display. For an aligned row named `#position`, use `\eqref{position}` for “(3)” or `[#position]` for “Equation 3”. Row IDs and display labels must be unique across both forms. See [mixed equations](mixed-equations.md).

For Markdown displays (`$$` or `\[`), a `\label{delta}` of up to 96 characters also identifies the XML equation node. Use `[#delta]` for the localized number, `[the displacement](#delta)` for custom text or `equation[ref="delta"]` in SCSS. Keep IDs unique across the document. See [display links](display-links.md).

In `@align`, the first top-level relation (such as `=`, `<`, `\leq` or `\approx`) sets the axis. A single explicit `&` overrides it. Comments beginning with `%` do not consume numbers. Use `\%` for a literal percent sign. See [error bounds](aligned-bounds.md). JS parsers can call `typiset.math.splitAligned(tex)` on a bare expression to obtain `{left, right}`.

Append `\notag` or `\nonumber` to an intermediate row to omit its number without advancing the counter. An unnumbered row cannot carry a `#id`. If all rows are unnumbered, the full width is available for math. See [selective numbering](selected-equations.md).

After a complete row, begin a continuation with `&=` or `&\leq` to reuse the alignment axis without printing the left side again. Put `\notag` on intermediate rows and a leading `#id` on the final step. See [continued derivation](continuation.md).

A numbered row can end with `\label{bound}` in place of a leading ID. Both forms support `\eqref{bound}` and `[#bound]`.

Use a unique label inside a display equation. References in prose link to the equation, including forward references. Markdown tables and `@table` also link equation numbers in cells and repeated headers. A single-page export keeps jumps within that page.

~~~md
The total energy follows from \eqref{energy}.

$$E = mc^2 \label{energy}$$
~~~

## Publication checks

- **IEEE.** The [IEEE DCAS author kit](https://ewh.ieee.org/soc/cas/dallas/dcas2014/authors_kit.pdf) illustrates a Letter conference layout with 10 pt body text and two 3.5 inch columns separated by 0.25 inch. This draft uses a 45 pt uniform margin, 252 pt columns and a 18 pt gap. Check the conference's exact margins, column spacing, numbering, page limits, absence of page numbers and PDF validation requirements. First-level headings use Roman numerals. The abstract starts in the first column.
- **ACM.** The [ACM guidance for LaTeX authors](https://www.acm.org/binaries/content/assets/publications/taps/latex-best_practices-06-may-2020.pdf) distinguishes review manuscripts from proceedings layouts. The 9 pt two-column draft and the single-column proof provide visual checks. The [ACM submission sample](https://authors.acm.org/binaries/content/assets/publications/taps/acm_layout_submission_template.pdf) covers metadata fields. Here CCS and reference text are visible manuscript content. The compiler does not generate production metadata, rights statements or TAPS source packages. Use the venue's requested template variant and official submission process.
- **Both.** Check embedded fonts, heading and caption styles, page breaks, running matter, cross-references, figure descriptions and print contrast in the intended output. These examples use the engine's default PDF typefaces. The IEEE print profiles hide folios. Page counts may differ from publisher proofs.

## Review preview

Substitute ieee for acm and use 612x792 for IEEE. The script replaces the authors in the template preamble and removes affiliation lines and the one-line publication block. Manually inspect acknowledgments, self-citations, images, metadata and supplemental material.

~~~sh
typiset build examples/acm.md review.typs --style examples/acm.scss --script examples/review.js
typiset export review.typs review.pdf --target 540x720 --format pdf
~~~

## Tune the layout

Give an appendix the heading `## Appendix {#appendix}`. This example starts it on a new page in print. Conditions use whole page dimensions in integer pt. Commas mean alternatives and AND intersects them.

~~~scss
h1 { text-wrap: balance; }
#appendix > h2 { break-before: page; }
section > p { line-height: 12pt; margin-bottom: 2pt; }
@media (max-width: 360pt), (width: 540pt) {
  #appendix > h2 { break-before: auto; }
  section > p { line-height: 15pt; }
}
~~~

- Lengths accept pt, pc, in, cm, mm and px. 96 px equals 72 pt. Values round to whole points. Size and leading inherit. Positive vertical margins collapse to the larger value and disappear at column boundaries.
- Both paper templates use `text-wrap: pretty` on body paragraphs. With equal line counts it prefers smaller word spacing and avoids a single short word on the last line when possible. Use `auto` for streaming line breaks. This option does not automatically hyphenate words.
- `text-wrap: balance` minimizes line count then balances Latin lines. Complex scripts and paragraphs over budget retain normal wrapping. `text-align` accepts auto, left, center, right or justify. Print paragraphs use justify to distribute free width across available spaces or CJK gaps, leaving the last line natural. At 360 pt or narrower the templates use auto to limit excessive spacing.
- Set `column-gap` in `@page` for each paper size (0–72 pt, default 16 pt). IEEE uses 18 pt. This is the space between columns. The `gutter` reserves binding space. An explicit `column-gap` on `h1` overrides the page default after media matching. The title also controls `typiset-folio: auto | none`. Give abstract and keywords `column-span: none` to enter body columns. Keep full-width fields first. In two-column papers, use `panels > heading, panels > image { column-span: all; }` for a wide comparison or target `table > heading, table > thead` for tables. Columns balance on either side of the object. Spans stay in source order without floating.
- Static `typiset-numbering` accepts decimal, upper-roman or upper-alpha. Full PDF exports include hierarchical bookmarks. Individual page exports omit them. Short reference identifiers such as `DOI 10.1093/comjnl/27.2.97` link to doi.org.
- Body paragraphs and headings accept `break-before: column | page | auto`. Set `break-after: column` or `break-after: page` to move the next block. A page request wins over a simultaneous column request. A final request creates no empty page. Use `break-after: avoid` to keep headings with following text and `break-inside: avoid` for short paragraphs. Content taller than one column can still split.

## Embedded font check

Pass `--font /path/to/NotoSerif.ttf --font-italic /path/to/NotoSerifItalic.ttf` to build with your own font files. Supply a matching bold file with `--font-bold` if available. The compiler subsets fonts for text, including generated labels. PDF export can fit ASCII labels to the reserved width. Without suitable input fonts the output may still use standard PDF fonts. Inspect the final PDF for embedded faces, code alignment and conference requirements.

## Column footnotes

Use `Timing starts at the first sample.[^clock]` in a body paragraph. After a blank line write `[^clock]: Timestamps use one device clock.` Keys accept ASCII letters, digits, underscores, dots and hyphens. The first use assigns the number and reserves space for the note in that column. Later references link to the same note. Inline mathematics is supported. Long notes split between measured lines across columns and pages. The first note starts with the citation. For multiple calls on one line, each later note follows the preceding note in full and may start in another column or page. Nested, duplicate, missing or unused notes are rejected. The reference and the opening of its first note must fit in one column.

Click a footnote number in the column footer to return to its first callout. Repeated callouts share that note. An individual page export retains the return link when both ends are on the page.

Definitions may follow each other on consecutive lines. Style one with `footnote[ref="clock"] { font-size: 8pt; }` or use `@media (max-width: 360pt) { footnote { font-size: 10pt; } }`. The default is two points below the page body size, with a minimum of 6 pt. Body paragraph selectors no longer match definitions. Footnote links can wrap and remain clickable in indexed exports.

Both templates use `footnote { text-indent: 12pt hanging; }` to offset continuation lines. Footnotes inherit proportional leading but reset the body’s fixed line height and indentation. Apply `footnote { line-height: 14pt; text-indent: 0; }` to set fixed leading and align all note lines.

When switching between columns and a spanning block, the following content can use the space above existing footnotes. The highest footer sets the lower boundary across the page. When space permits, notes from successive column groups share the same page. Each group keeps its column widths and appears below earlier groups. A forced page break resets the footer area.

## Floating figures and tables

Use inline references, citations and Markdown links inside a caption, for example `![Trace from [@knuth1984].](profile.png) {#trace}`. The image path stays literal. Build [the caption example](caption-links.md) with `--bib references.bib` and the conference stylesheet.

Give a standalone image an ID with `![Signal](profile.png) {#wide-trace}`. Write `See [#wide-trace].` before or after it for a numbered link. Markdown images and `@figure` share a counter. The conference styles span figures with a `wide-` ID on targets at least 540 pt wide.

A standalone `![Sample trace](profile.png)` uses the `figure` selector. This example centers captions and spans the first figure in each parent across both columns on Letter and A4. Later images keep the column width. On narrow screens all images fit the text width.

~~~scss
figure { font-size: 11pt; text-align: center; }
@media (min-width: 595pt) {
  figure:first-of-type { column-span: all; font-size: 8pt; }
}
~~~

Set `float` on a DSL environment such as `figure`, `panels` or `table`. A declaration on the image, drawing, first panel or table header takes precedence, including `float: none`. Values `top` and `bottom` place the object at the respective column edge with space reserved for footnotes. Use `auto` for source order with deferral when the object does not fit. The default `none` keeps source order. Adjacent package captions move with the object. Oversized tables retain row breaks and repeated headers. Deferral fills space with following prose only up to a legal break and never passes forced breaks, another float or a section heading.

~~~scss
@media (min-width: 595pt) {
  figure { float: top; }
  table { float: bottom; }
}
~~~

## PDF document properties

Full exports write title, authors, abstract and keywords to both PDF Info and XMP. Each `@author` line becomes one ordered creator entry. Separate keywords with commas or semicolons. Metadata follows the manuscript after build scripts run, so the review script supplies only the anonymous byline. Inline equations appear as ellipses in metadata. Single-page extracts omit document-level properties. Check any publisher-assigned DOI, rights and required submission metadata separately.

## Editor preview

~~~cpp
#include <typiset/article_session.hpp>

typiset::ArticleSession preview(typiset::compile("@article\n# Paper\nAlpha\n\nBeta"));
auto initial = preview.reflow({612, 792});
auto paragraph = preview.document().blocks.at(1);
paragraph.text = "Updated paragraph.";
preview.replace_paragraph(1, paragraph);
auto updated = preview.reflow({612, 792});
~~~

The session caches measured body paragraphs for one target with an 8 MiB default budget. Replace a whole lowered paragraph with valid inline offsets and the same anchor. Rebuild the session for structural, numbering or font resource changes. One quarter of the budget stores pagination decisions. Reflow reuses breaks where the inspected rows still match, recalculates displaced floats and rebuilds links. The counters `reused_page_plans()` and `computed_page_plans()` count page fragments within a flow. A spanning figure can split one page into several fragments. BookReader retains up to 32 indexed page records and 4 MiB by default. Use set_page_cache_bytes(0) to disable retention.

Long DOI resolver URLs (up to 512 ASCII bytes including `https://doi.org/`) stay clickable across columns and pages. Each fragment points to the complete URL. Oversized identifiers can wrap after an existing slash, underscore or hyphen.

### English hyphenation

Both templates set `hyphens: auto` on body paragraphs. The inherited default is `manual`. Override it for names or passages in other languages. Automatic breaks use the bundled US English patterns on plain ASCII words of 5–64 letters. Acronyms, mixed-case identifiers, linked labels and code blocks are excluded. With `text-wrap: pretty`, the engine keeps a whole-word plan if the extra spacing stays within one natural space per gap. Otherwise it can break words and reserves room for the visible hyphen.

The manuscript keeps the original spelling. The PDF marks automatic hyphens with empty `ActualText`. Extractors that honor it omit these glyphs and retain literal hyphens such as the one in `well-known`. Line breaks may still appear in copied text. Use a reader with this property and the same patterns when reflowing the archive. The pattern source and distribution notice are in `third_party/hyphen/en_us.hpp`.

### Running heads

Set `typiset-running-head` on `h1`. The default is `none`. The ACM example uses `title` at widths of 540 pt and above. Use `section` for the first level-two heading on the page, falling back to the most recent section or the paper title. The first page has no running head. The engine centers a single line in the top margin and reduces its font to 6 pt if needed. It omits a head that still cannot fit. Heads do not change pagination or add outline entries.

```

A paragraph with `break-inside: avoid` moves intact when it fits an empty column. If it exceeds the full column height, normal `orphans` and `widows` rules apply so prose can begin beneath the title.

For a multi-paragraph environment such as `proof { break-inside: avoid; }`, an explicit page or column break divides the keep into separate groups. Each group stays together if it fits a fresh column. Taller groups may split while retaining local heading and paragraph rules.

By default, the engine balances the final columns in a group, including before a forced page break. Set `h1 { column-fill: auto; }` to fill each column in sequence up to the available height. Use `column-fill: balance` to restore balancing. An explicit column break still advances to the next column.
@media (min-width: 540pt) {
  h1 { typiset-running-head: section; }
}
```

### Page margins

Inside `@page`, `margin` accepts one to four values in CSS order. Two values set vertical and horizontal margins. Three set top, horizontal and bottom. Four set top, right, bottom and left. A later `margin-left`, `margin-right`, `margin-top` or `margin-bottom` overrides its side. Without a shorthand, supply all four sides. The binding gutter adds to the left on odd pages and the right on even pages. Folios center on the text area.

The ACM reading profile uses `margin: 48pt 54pt 60pt`. Uniform profiles retain the original encoding. Unequal margins require a reader that recognizes the extended profile. In the column field, marker `0x4D47` precedes right, bottom, left and the actual column count. The existing margin field supplies the top edge.

Page lengths accept `pt`, `pc`, `mm`, `cm`, `in` and `px` (96 per inch). Paper dimensions retain 0.001 pt precision in the archive and PDF MediaBox. Target keys, margins, font sizes and layout coordinates still use whole points. For example, the 595 × 842 target exports A4 at 595.276 × 841.890 pt, while an explicit `595pt 842pt` remains exactly that size. Fractional paper dimensions require a reader that supports the extended encoding. A single length gives a square page. Use two lengths for width and height, or a named paper (A3, A4, A5, Letter, Legal, Ledger) with optional `portrait` or `landscape`. For example, `size: A4` and `size: 210mm 297mm` select the same 595 × 842 pt target.

### Line spacing

Use `line-height: 1.2` to inherit a factor, `line-height: 14pt` for fixed leading, or `line-height: normal` to reset it. Unitless factors from 0.001 to 8 are stored to three decimal places and applied after the target font size is known. Footnotes apply the factor to their smaller type. Fixed body leading does not carry over into footnotes. The engine rounds cumulative distances within a paragraph, so five 1.2 intervals at 9 pt span 54 pt. The minimum step is the font size plus one point. Tall formulas can add clearance.

### PDF compatibility checks

With Python packages `pikepdf` and `pypdfium2` installed, run `ctest -R paper_pdf_compat -C Release --output-on-failure` from the build directory. CTest generates both paper families and their review variants. The test checks PDF syntax with recovery disabled, then renders every page and reads the text through PDFium. Without these optional packages the check is skipped. For recipients who lack compatible local fonts, build with `--font NotoSerif.ttf --font-italic NotoSerifItalic.ttf` to embed subsets. Changing the font may change line breaks.

### Bold italic text

Weight and slant cascade independently. Use `term { font-weight: bold; font-style: italic; }` for emphasized terms. Reset only the slant with `font-style: normal`. With base PDF fonts, combined text uses Times-BoldItalic. With embedded fonts, pass `--font-bold-italic BoldItalic.ttf` alongside `--font`, `--font-bold` and `--font-italic`. Supply the matching face for a static font. Variable font subsets request weight 700 and the italic or slant axis. Missing styles may be synthesized. Subsets include characters needed by conditional block styles before the reader selects a target.

### Paragraph breaks

Both templates use `orphans: 2; widows: 3;` in print body paragraphs. A split leaves at least two lines at the foot of the old column and three at the top of the next column or page. At 360 pt and below the templates reduce `widows` to 2. Both properties inherit, default to 2 and accept integers from 1 to 255. When no permitted break fits even an empty column, the engine relaxes these constraints to keep the text moving.

### Citing several works together

Write `[@knuth1984; @knuth1997]` or use commas between keys. The numeric style displays separate linked numbers such as [1], [2]. With `@cite-style author-year` the same group produces (Knuth, 1984; Knuth, 1997). Repeated keys within one group appear once, in input order. Each work retains its own `ref[target="knuth1984"]` styling and destination. A group accepts up to 256 entries. Keep narrative forms such as `[+@knuth1984]` separate.

Build [the grouped citation example](citation-groups.md) with `typiset build citation-groups.md groups.typs --bib references.bib` from this directory. Change `@cite-style numeric` to `@cite-style author-year` to compare styles.

Use `[@knuth1984, p. 97]` or `[@hopper1952; @knuth1984]` in Markdown cells and `@table`. Table and prose citations share numbering and bibliography destinations. Build [the comparison tables](table-citations.md) with `typiset build table-citations.md tables.typs --style ieee.scss --bib references.bib`.

Cells also accept `[source](https://github.com/elite-lang/Lex)`, `[method](#method)`, `[§method]` and `[#figure-id]` without a citation in the same row. See [table links](table-links.md).

Use `[@knuth1984, p. 97]` for one page and `[@hopper1952; @knuth1984, pp. 97-99]` for a group with a range. Author-year prose also accepts `[+@knuth1984, p. 97]`. A locator links to the bibliography entry. Different locators for the same source keep the same reference number. Ranges require two increasing positive page numbers.

The IEEE example sets `p { typiset-citation-ranges: compact; }`. Three or more consecutive ascending numeric citations separated by a comma and space become a range such as `[1]-[4]`. Both endpoints remain clickable and all four entries appear in the bibliography. A page locator interrupts the range. Author-year citations keep their labels. Use `none` (the default) to keep every link visible. Set this property before pagination, outside target conditions.

Use `p { typiset-citation-ranges: grouped; }` to render a numeric citation group as `[1, 2, 3]`. Each number retains its own link. Citations with locators keep separate brackets.

### Unnumbered sections and appendices

Use `## Acknowledgments {#acknowledgments}` or `## Data availability {#data-availability}` for an unnumbered section. Its subheadings remain unnumbered. Give each appendix a unique ID starting with `app-`, for example `## Reproduction {#app-reproduce}`. Cite it with `[#app-reproduce]`. The templates select these headings with `section[id^="app-"] > h2` and apply `typiset-numbering: appendix`. The appendix sequence runs from A through Z, then AA, independently of the main text. Use `typiset-numbering: none` for other unnumbered headings. Both kinds remain in the PDF outline.

### Review line numbers

In a project created with `typiset init`, run

```sh
typiset build paper.md review.typs --style paper.scss --script review.js --line-numbers continuous
typiset export review.typs review.pdf --target 612x792 --format pdf
```

Use `page` to restart at 1 on each page. Omit the script for a signed draft. In SCSS, use `h1 { typiset-line-numbers: page; }` or select `continuous` or `none` (default). The CLI adds a final h1 rule. Numbers follow body paragraphs in reading order after pagination, excluding headings, display equations, tables, captions and notes. Allow 4 pt plus 4 pt per digit in the left margin and, for two columns, in the right margin too. More than two columns are unsupported. Check acknowledgments, links and body text manually for identifying details before anonymous review.

### Blinding acknowledgments

Write the level-two heading at the start of a line as `## Acknowledgments {#acknowledgments}`. The review script replaces the heading and its contents, including subsections, with a neutral heading and notice. The anchor still works. The next level-two heading resumes normal output. Global `@ref` and footnote definitions are kept so earlier citations continue to resolve. Review those separately. A heading without this ID stays visible. This script cannot guarantee anonymity.

### Hanging indentation

The adjacent sibling selector `section > h2 + p` matches a paragraph immediately following its heading under the same parent. Blank lines do not interrupt adjacency. A table, equation or list does. Both templates suppress the opening indent only after a heading. To change the spacing after a table, use `table + p { margin-top: 6pt; }`. Matching uses XML order even if the table floats.

Use `reference { text-indent: 16pt hanging; }` to leave the first line flush and indent every continuation by 16 points. The pocket template uses 20 points. A regular `text-indent: 8pt` indents only the first line. Use `text-indent: 0` to align all lines. Both forms inherit, accept lengths up to 100 points and work in target conditions. On very narrow columns the layout reserves at least two font sizes of available width where possible.

The IEEE and ACM templates set `reference { break-inside: avoid; }` to keep each short entry in one column or on one pocket page. An entry taller than the available column can continue in the next column or page. Use `reference { break-inside: auto; }` after importing the template to allow ordinary line breaks across columns.

Click a numbered bibliography entry’s bracketed label to return to its first visible citation. A number hidden inside a compressed range gets a return link only if it appears separately elsewhere. A standalone page omits a return link to another page, even if a later citation appears on the exported page. For author-year BibTeX entries, click the first printed publication year to return to the first citation. The clickable year includes any disambiguation suffix such as `2024b`. Repeated years in titles, journal details and access dates do not create extra return links.

The generated bibliography heading matches `h2.bibliography` independently of chapter styles. Use `h2.bibliography { break-before: page; }` to start the references on a fresh page. A heading appears only when at least one work is cited. When nothing is cited, the generated heading is absent during CSS matching. Source reference records remain selectable. A user-written `<h2 class="bibliography">` is a separate element and matches the same class selector.

### Software and data links

Build `software-references.md` with either conference stylesheet. Separate links in an `@ref` entry with whitespace. Each DOI or supported HTTPS address gets its own PDF link, even across columns. Write `DOI 10.1093/comjnl/27.2.97`, `doi:10.1093/comjnl/27.2.97` or the full doi.org HTTPS URL. The compiler also recognizes GitHub and GitLab paths, Zenodo `/records/` and arXiv `/abs/` and `/pdf/`. Use plain ASCII paths with letters, digits, slashes, periods, hyphens, underscores or tildes. Other hosts, queries, fragments and addresses longer than 512 bytes stay plain text. This does not check whether a resource exists.

For a custom internal label, use `[the experiment](#run)` or `<a href="#run">the experiment</a>`. The ID can belong to a later heading, table or numbered step. Style internal labels with `a[href^="#"] { font-style: italic; }`. Missing destinations fail compilation. Standalone page exports keep the text and omit links to other pages.

In prose, write `[lexer](https://github.com/elite-lang/Lex)` or `<a href="https://github.com/elite-lang/Lex">lexer</a>`. Both produce an inline `a` element. Style its label with `a { font-weight: bold; }`. Use a plain text label and a supported HTTPS address. Explicit HTTPS links to unsupported targets fail compilation. Each wrapped line links to the same address.

### BibTeX artifacts

Build the fictional multilingual sample with a font covering all names and titles.

```sh
typiset build artifacts.md artifacts.typs --style acm.scss --bib artifacts.bib --font NotoSerifSC.ttf
typiset export artifacts.typs artifacts.pdf --target 612x792 --format pdf
```

Use `software` or `dataset` with `version` and `publisher`. Technical reports use `techreport`, `institution` and `number`. For arXiv preprints use `misc` with `archivePrefix={arXiv}` and `eprint` including any revision suffix. Supply `url` and `urldate` for online sources. Identical canonical DOI and arXiv URLs appear once. Use `organization` for a corporate author. When year is absent, date may supply YYYY, YYYY-MM or YYYY-MM-DD. Fields are plain text. The manuscript language controls software, dataset, version and access-date labels. Use `@article zh-CN` for Chinese. Names, titles and links keep their source text.

Author-year citations with the same displayed author label and year receive suffixes in first-citation order (a through z, then aa). Only cited works count. The suffix follows the year in both the citation and bibliography, even with a page locator. In the example, version 2.1 is cited before 2.0, so their labels are 2025a and 2025b respectively.

### Author names in the bibliography

The IEEE sample uses `reference { typiset-bib-names: initials; }` and ACM uses `full`. The default `source` keeps the original author string after BibTeX text normalization. This static property affects imported entries only. Write `de La Cruz, Jean-Paul` for an explicit family name, `Smith, Jr., Anna Maria` for a suffix, or `author = {{Research and Design, Inc.}}` for a literal organization. For ambiguous names prefer the comma form. Full names cannot be recovered from initials. To compare, build `citation-groups.md` with `--bib references.bib` and either conference stylesheet.

### Bibliography layout

Use `reference { typiset-bib-style: ieee; typiset-bib-names: initials; }` or `reference { typiset-bib-style: acm; typiset-bib-names: full; }`. These static presets arrange English BibTeX articles, conference papers and books. Supply `journal`, `volume`, `number` and `pages` for journals, `booktitle` for proceedings, and `edition` (for example `2nd`), `publisher` and `address` for books. The default style, Chinese manuscripts and other record types retain the general format. Handwritten `@ref` entries retain their supplied text. Citation numbering is independent. Check the resulting draft against your venue’s instructions.

### Ordering references

Add `h1 { typiset-bib-order: author; }` to the manuscript stylesheet. The default `citation` orders works by first use. With `author`, BibTeX entries sort by family names in author order, then year, author text, title and key. Manual entries use their literal text. Comparison uses lowercase Unicode strings without language-specific collation. Numbers reflect bibliography positions. Citation groups retain input order and year suffixes still follow first use. Set this before pagination, outside media rules. Try `typiset build citations.md sorted.typs --style author-order.scss --bib references.bib`.

### Pinyin order

Use `h1 { typiset-bib-order: pinyin; }` to transliterate names with ICU, ignoring spaces, case and tone marks. Check polyphonic surnames. Set `sortname={Shan Ning}` for 单宁 to override the reading. Both author and pinyin modes accept `sortname`, `sortyear` and `sorttitle` without printing those fields. For reproducible ordering across ICU versions use explicit Latin sort names with `author`. The compiler detects ICU uc and i18n or the MSVC Windows SDK ICU library. With `-DTYPISET_PINYIN=OFF` or no ICU, pinyin sorting reports an error. Reading compiled pages needs no transliteration.

```sh
typiset build pinyin.md pinyin.typs --bib pinyin.bib --style pinyin.scss --font NotoSerifSC.ttf
typiset export pinyin.typs pinyin.pdf --target 595x842 --format pdf
```

### Standalone reader verification

After running the full CTest suite and building the reader, run `python tests/paper_reader.py build-reader/typiset build` from the repository root. On Windows use `build-reader/Release/typiset.exe`. The last argument may also point to a copied directory of conference TYPS files and their corresponding PDF proofs from another system. The test compares ten full PDFs byte for byte and verifies the text, render and local links of indexed pages. Use the CI version of PyMuPDF (1.26.7) for extraction tests. PyMuPDF 2.3 on Ubuntu returned a reversed Arabic line for the two mixed-script golden files. Install pikepdf and pypdfium2 for the additional structural and rendering checks.

### Keeping short proofs together

Use `proof, theorem { break-inside: avoid; }` to keep a heading, its paragraphs and display equations together. The conference templates request this for proofs, theorems, lemmas, corollaries, propositions and definitions at widths of 540pt and above. Each environment ends independently. Explicit breaks still take priority, and an oversized proof can continue in a new column. Try `typiset build proofs.md proofs.typs --style ieee.scss`.

### Breaks around a proof

Build `proofs.md` with `--style proof-breaks.scss`. At 612×792 the product lemma starts in the right column and the next section begins on page two. At 280×540 the forced breaks are inactive. `theorem { break-after: avoid; }` keeps the final line with the next block when possible. Apply it selectively when that block is a proof. An environment's `break-before` applies only to its first block and `break-after` only to its last. Explicit page breaks outrank column breaks, which outrank avoidance.

### Full-width environments

Build `wide-proof.md` with either conference stylesheet. At widths of 540pt or more, IDs beginning with `wide-` on a theorem, lemma, proof, algorithm or table request the full text width. In a custom stylesheet use `theorem#wide-gap { column-span: all; }`. The setting reaches the immediate package rows, including captions and display equations, and stops at the environment boundary. A direct child rule such as `proof > p { column-span: none; }` overrides the group setting. Table cells and grouped panels still share their layout container.

## Contributions and experiment steps

Use `ul { list-style-type: disc; }` for round bullets. Unordered lists also accept `circle` and `square`. A rule on an individual `li` overrides the parent list. Markers are fixed at build time. The default remains a hyphen, and ordered lists retain their numbers.

Start top-level items at the left margin. Consecutive items with the same delimiter form one list. The first number sets the starting value. Use `1.` or `1)` for ordered items and `-`, `+` or `*` for unordered items, rendered with a dash. A blank line ends the list. Both templates apply hanging indents via `ol > li` and `ul > li`. Indented prose continues the current item. Indent a marker to open a sublist. Return to a previous indentation to resume its counter. Up to eight levels are supported. Tabs advance to the next multiple of four spaces. Each additional level adds 16 pt by default, subject to the one-third column width limit. Override the total offset with `ol > li > ul > li { margin-left: 12pt; }`.

In an article, add `## Method {#method}` and write `[§method]` for the numbered link or `[#method]` for the title. Forward links work. The same second section reads **Section II** in IEEE and **Section 2** in ACM. Use the title form for unnumbered sections. See `protocol.md`.

Use `[§protocol, §archive]` to link several numbered sections. The group preserves the first occurrence of each ID in the order you write them. Each number links to its own heading. A group accepts up to 256 entries, including duplicates.

~~~md
1. Collect measurements.
   - Record latency.
   - Record throughput.
1. Compare the two models.
   Repeat each trial five times.

- Report accuracy.
- Include confidence intervals.
~~~

In `protocol.md`, append `{#measure}` to the first line of an ordered item and cite it with `[#measure]`, even earlier in the paper. Consecutive ordered ancestors supply the path in **Step 2.2**. An unordered parent starts a fresh numbering path. Use `li#measure` for styling and `[#prepare, #report]` to cite several steps.

Both templates use `li:has(> ol, > ul) { break-after: avoid; }` to keep a parent with its first subitem when space allows. This subset of `:has()` accepts up to 64 direct child tag names, each preceded by `>`. It contributes the specificity of one tag. Use `li#prepare { break-after: auto; }` to allow a break after a particular step.

Both templates also use `li:nth-last-of-type(2) { break-after: avoid; }` to keep the final pair of sibling items together when possible. Use `section > p:last-of-type` for the final paragraph even if a figure follows, or `p:last-child` only when the paragraph ends the section. Both families support `first`, `last`, `only`, `nth` and `nth-last`. Position formulas include `2n + 1` for odd positions and `-n + 2` for the first two positions in the counting direction. Positions follow XML source order, including when references are subsequently sorted.

## Citing source lines

Import `@import listings` and open a fenced listing with `:::code #mean [lines=2-6 start=100] Incremental average`. Close it with `:::`. Both options are optional. `lines` selects one source line or an inclusive range, counting from one including blank lines. `start` sets the displayed number of the first **input** line. This excerpt shows 101 through 105. Only the selected lines are published.

Use `[#mean]` for the listing, `[#mean:103]` for the numbered line or `[the update](#mean:103)` for custom text. Keep `ID:number` available for line anchors within the 96-character ID limit. Wrapped fragments share a single number. See [running mean](listing-lines.md).

Add `highlight=103` or `highlight=102-103,105` inside the brackets to emphasize **displayed** line numbers. Ranges must be disjoint and lie within the excerpt. Both conference styles color these lines blue. Override `code.highlight { color: #773311; }` to change the color, including wrapped fragments.

Use a `wide-` ID such as `:::code #wide-merge Merge two summaries` to span both columns on paper. Normal columns resume after the listing. Both templates try to keep each wrapped source line intact, the heading with the first two lines and the last two lines together. Groups taller than a column may split. See [merging summaries](wide-listing.md).

## Rotating figures and panels

With `@import figures`, add `| rotate=90` to an image line in `@figure` or `@panels`. Positive degrees turn clockwise. Use 0, ±90, ±180 or ±270. The compiler crops in original pixel coordinates, rotates the RGB samples without interpolation, then leaves sizing to layout. Captions stay upright. Custom parsers can pass `{rotate: -90}` in the options for `node.image` or `node.panel`. See [scan orientations](rotated-panels.md).

### Image caption spacing

Set `caption-gap` on `figure` or `panels` to control the space between the image and its caption on either side. The property inherits. Target a single panel with `image#reverse { caption-gap: 2pt; }`. Use absolute lengths from 0 to 256 pt. When omitted the gap is half the base text size rounded down to whole points. Outer margins are separate. Build `rotated-panels.md` with [IEEE](ieee-captions.scss) or [ACM](acm-captions.scss) to compare print and pocket spacing. Archives using this declaration require a reader that recognizes it.

For a local variant, start a sibling SCSS file with `@use "ieee";` or `@use "acm";`, followed by overrides. Each file may start with one such directive. Resolution tries `_name.scss`, `_name.sass`, `name.scss`, then `name.sass` in the same directory. The chain may contain up to 16 files including the entry point. Cycles are rejected. This is a limited LibSass preprocessing step.

### Comparing panels

Use `panels { panel-columns: 2; panel-align: caption; }` to compare images with different aspect ratios. `panel-columns` accepts `auto` (the default width-based grid) or 1–4 columns, capped by the panel count. An explicit number overrides automatic reflow. Use a media rule for narrow pages. `panel-align` positions whole panels within each row using `top` (default), `center`, `bottom` or `caption`. The last option aligns the first caption lines and falls back to top alignment if the row would exceed the available column height. The first panel supplies the group settings. Apply both properties to `panels`. Use an updated reader for files with these declarations.

Build [three windows](panel-grid.md) with [IEEE](ieee-panels.scss) or [ACM](acm-panels.scss) to compare a three-column spread and a single-column pocket view.

### Content-aware table widths

In `@table`, write `widths: 6*,auto,auto` to give the first column six shares and the two reading columns one share each. Unlike `*`, `auto` reserves room for unbroken words and inline formulas in headings and cells and the combined widths on both sides of a decimal point for simple numeric columns. When space is scarce, flexible columns give up extra space proportionally above their two-em minimum. Fixed point widths stay fixed. The estimate uses natural formula widths and, when fonts are embedded, shaped Unicode advances and line-break opportunities. If space runs out, wrapping and formula scaling can still occur. See [formula columns](formula-columns.md). Use an updated reader for `auto` tracks. See [calibration readings](auto-columns.md).

### Scientific readings

In `@table`, keep a reading in one cell, for example `-12.30(4)e-3`. The optional sign, trailing zeros, parenthesized uncertainty and exponent remain literal. Simple numbers and scientific readings in the same column align on the mantissa decimal point when space permits. For `7e-5` the alignment point is just before `e`. Use `auto` to reserve space for both sides. Put units in the header. A nonnumeric entry disables decimal alignment for that column. See [instrument readings](scientific-values.md).

### Mean and uncertainty

For a column of paired readings, type `12.3 ± 0.04` or `12.3 +/- 0.04`. Use `--font` with a font containing ± for the Unicode form. Both forms preserve the input spelling. Each side accepts a decimal or scientific number. The error must be unsigned. With enough space, the column aligns on the separator. Keep ordinary numbers and paired readings in separate columns for alignment. See [runtime measurements](mean-error.md).

### Table row spacing

Use `table { table-row-padding: 2pt; }` for Markdown pipe tables and `@table`. The inherited value adds equal space above and below the content, preserving column widths. Use an absolute length from 0 to 72 pt. If omitted, each side uses one third of the cell font size rounded down, with a minimum of 2 pt. In `@table`, use `table > thead` for the repeated header and `table > tr` for body rows. A Markdown pipe table has one style for all rows. See [measurements](row-spacing.md) with [IEEE](ieee-rows.scss) or [ACM](acm-rows.scss). Files using this property require a reader that understands it.

### Responsive table type

Apply `font-size` and `color` on `table` for both Markdown pipe tables and `@table`. The latter also accepts `table > thead` and `table > tr` to distinguish the repeated header and body rows. Each target measures automatic tracks with the resolved font sizes. Build [calibration readings](auto-columns.md) with [IEEE](ieee-table-type.scss) or [ACM](acm-table-type.scss) to see smaller type and a blue header on narrow pages. Use a current reader for conditional table styles.

### Styling a command with a class

Put one class before the title, after the optional anchor, as in `@table #results {.compact} Measurements`. A rule such as `table.compact { font-size: 7pt; }` applies to the environment. The caption remains “Measurements” and the reference remains `[#results]`. The LaTeX converter uses this class for tables with a local `\tabcolsep` of 3pt or less.

### Natural column widths

Use `fit: natural` at the start of an `@table` with automatic columns. Combine it with `width: 90%` to set the overall measure. Columns share space in proportion to their widest body cells. Headings can wrap down to the longest word. The font size stays under stylesheet control. Omit `widths:` when using this option.

### Grouped column headings

Place `groups: Input | Serial | > | Parallel | >` after optional `widths:` and before `Batch | Mean | P95 | Mean | P95`. Each `>` extends the preceding heading by one column. Use the same delimiter and column count as the data. Both header rows repeat together. Style them with `table > thead`, or select the groups with `table > thead:first-of-type`. The `auto` calculation uses the lower column names and data. Charts read the lower names and can qualify them by group. See [timings and chart](grouped-table.md). Grouped headers require a current reader.

### Comparing two series from one table

Import `tables` and `charts`. Inside `@bars` or `@line`, write `from #times: Batch -> Serial.P50, Parallel.P50`. The two series share a vertical scale and have separate legend markers. Use `Group.Column` when column labels repeat. An exact column name takes precedence. One series also accepts qualified names. Both measures must be numeric and refer to different columns. Categories follow table order at equal horizontal intervals. A line requires 2–12 categories, bars 1–12. See [runtime comparison](compare-series.md).

A JavaScript parser receives `readTableGroups(id)` alongside `readTable(id)`. The former returns a frozen array with one expanded group name per column, or `undefined` without a grouping row. The latter still starts with column names.

### Scatter plots

Import `charts` and write `@scatter` followed by indented `x y` pairs, one per line. Alternatively use `from #samples: Time -> Probe A, Probe B` for one or two numeric series from a preceding table. By default the axes are linear and share the full data range. Repeated x values are valid. Use `@line` for equally spaced categories. Include units in the title or caption. Each series accepts 1–200 points. Rescale the input if the range is too small relative to its offset or tick labels are too wide. See [irregular sampling](scatter.md).

For base-10 axes put `scale: log-x`, `scale: log-y` or `scale: log-log` on the first indented line before the pairs or `from`. Only coordinates on a logarithmic axis must be strictly positive, including the second series. See [search index scaling](log-scatter.md).

### Discontinuous functions

Import `plot` and put `exclude: -pi/2, pi/2` directly after `tan(x)` inside `@plot`. Each function accepts one list of up to 32 distinct constant expressions within the x range. The renderer skips intervals touching those positions for that function only. It also refines sharp bends and breaks unresolved jumps. Sampling can miss narrow features, so specify known poles and set `y: -4..4` to keep nearby finite values from overwhelming the scale. See [discontinuous functions](discontinuities.md).

### Four-state timing diagrams

Import `sequence` and write `@timing` with one indented `Data: X101 ZZX0 1010` row per signal. Use `0` and `1` for low and high, `X` for unknown (crossed diagonals) and `Z` for high impedance (center line). Lowercase x and z work too. Spaces and tabs group slots without adding time. Use 1–14 unique signal names and an equal count of 1–16 slots per row. See [bus turnaround](bus-timing.md).

### Nested sequence calls

Import `sequence` and use `@sequence`. Write `Client => Server: fetch` to open an activation and `return: response` to close it with a dashed reply to the caller. Only the current callee can open a nested call. Self calls such as `Server => Server: parse` get an offset bar. Plain `->` messages and dashed `-->` replies leave the stack unchanged, including `Worker -> Worker: retry`. Use up to five participants and 14 lines including returns. See [nested calls](nested-calls.md).

### Gantt milestones

Import `gantt` and write one row per task under `@gantt`. Optionally start with `start 2025-12-30`. Use `Analysis: 2d`, `Audit: 1d at 2025-12-30` and `Freeze: milestone after Analysis, Audit`. A diamond consumes no time. Explicit `after` dependencies draw arrows and start the successor when the last prerequisite finishes. An unscheduled row follows the previous row without an arrow. Dates use calendar days. Cross-year plots show years above dates. Use up to 14 rows over 3660 days. See [a revision schedule](release-plan.md).

### Voltage sources and diodes

Import `circuit` and write `IN -- D1 Si -- OUT` under `@circuit`. A diode's cathode bar faces the second node. For `IN -- V1 5V -- GND` the positive terminal faces the first node. Prefix either component with `reverse` to swap its terminals on the rail or a grounded branch. Use distinct numbered identifiers across the diagram. These symbols describe connectivity and orientation only. See [circuit polarity](polarity.md).

### Linking to titles that end in numbers

Write `[#third, #first, #second]` to link to headings such as `## Trial 3 {#third}` in reading order. Each distinct heading keeps its complete title and link. Repeated IDs appear once. The same applies to XML anchors whose text supplies the label. Automatically numbered objects such as theorems still support range compression. See [three trials](title-links.md).

### Continuation captions

Start the body of `@table` with `continued: More trials` before `widths:` or `groups:`. The plain text (up to 256 UTF-8 bytes) wraps above the repeated header at each column or page break. Omit it to retain `(continued)`. The original caption keeps its anchor. Older readers can open existing files but need an update to read tables that use this field. See [paired measurements](continued-table.md).

### Merged data cells

In the body of `@table`, each standalone `>` extends the previous cell one column to the right. Write `Default | > | A` followed by `^ | ^ | B` for a rectangle spanning two columns and two rows. Repeat `^` across the full width when extending downward. The rectangle stays together at column and page breaks. Charts read the shared value in each covered position. Use `groups:` to span header cells. See [matched runs](merged-cells.md).

### Space around group rules

In `@table`, `table { table-rule-gap: 4pt; }` adds 4 pt on each side of each `---` separator and the rule below a grouped header. It leaves ordinary rows and the outer rules unchanged. The gap defaults to zero and accepts absolute lengths from 0 to 72 pt. Target `table > tr` for body separators alone. A rule stops at a vertically merged cell. See [grouped measurements](rule-spacing.md) with [IEEE](ieee-rules.scss) or [ACM](acm-rules.scss). Update the reader before using this property.

### Different widths in one panel row

Use `panels > image#full { panel-weight: 2; }` to give the overview twice the space of each unstyled sibling. Weights are integers from 1 to 100 and default to 1. After reserving gutters, each row divides its available width by weight. The image's `width=80%` then applies inside that space. A single-column panel uses the whole slot. See [sampling windows](panel-grid.md) with [IEEE](ieee-weighted.scss) or [ACM](acm-weighted.scss). Use an updated reader for weighted panels.

### Check native PDFs with embedded fonts

Run the optional check below from the repository root with Python and PyMuPDF installed. It builds the IEEE and ACM papers and twelve examples in print and narrow formats. It checks embedded fonts, extractable page text, internal destinations and indexed rendering. Supply a font family covering the examples. The files are native PDF exports. Raster comparisons are used only for testing.

```sh
python tests/portable_papers.py build/typiset examples NotoSerif.ttf NotoSerifItalic.ttf build/portable --reader build-reader/typiset
```

Every page must contain visible text. Install `pikepdf` and `pypdfium2` and append `--strict-pdf` to reject structural warnings and unexpected control characters. PDFium then compares extracted text and rendered pixels for every indexed page against its counterpart in the full document.

Omit `--reader` to use the compiler executable for export. On Visual Studio builds use the configuration directory and `typiset.exe`.

### Copying math from PDF

The PDF keeps the original vector outlines and supplies the compiled TeX expression as selectable text, without delimiters or equation labels. For a display split across lines the first fragment carries the full expression. Alignment cells are separate expressions. Readers may normalize spaces. For [mixed-direction lines](bidi-math.md), the whole-line replacement includes inline TeX in logical order. With the embedded fonts below, MuPDF and PDFium extract the same text after whitespace normalization on both full and indexed pages. Readers that ignore PDF `ActualText` may copy placeholder characters. Build with Noto Serif, Noto Sans Hebrew and Noto Sans Arabic using three `--font` arguments. Rebuild existing page indexes with the current compiler and use the matching reader for formula selection.

### Reuse journal names in BibTeX

Define strings before use in the same file. Names ignore ASCII case. The month names `jan` through `dec` are predefined. Use `#` to concatenate values, including numbers. Include spaces inside the quotes. Duplicate names and forward references are errors. Each value accepts up to 4096 parts. All expanded values together are limited to 16,777,216 UTF-16 code units per import.

```bibtex
@string{journalName = "The " # {Computer Journal}}
@article{knuth1984,
  author = {Knuth, Donald E.},
  title = {Literate Programming},
  journal = journalName,
  year = 1984
}
```

### Share conference details

Use `@proceedings` as a metadata record in the same file, before or after its papers. Cite the papers directly. Each `@inproceedings` can override the venue, year, publisher, address, volume, number, series or month. Authors, page ranges, URLs and DOIs stay local to each paper. Nested references are rejected.

```bibtex
@proceedings{meeting, title={Annual Forum}, year=2023, publisher={Sample Press}}
@inproceedings{one, author={Doe, Jane}, title={First}, pages={5--7}, crossref={meeting}}
@inproceedings{two, author={Lee, Tao}, title={Second}, year=2024, crossref={meeting}}
```

### Cite a thesis

Build [the example](theses.md) with `--bib theses.bib` and either conference stylesheet from the examples directory. The [records](theses.bib) show `@phdthesis`, `@mastersthesis` and `@thesis`. Supply `school` or `institution`. Use `address` or `location` for the city and `type` to specify the exact degree label, such as `M.A. thesis`.

### Cite chapters in an edited book

Build [chapters.md](chapters.md) with `--bib chapters.bib` and either conference stylesheet. In [the bibliography](chapters.bib), `@incollection` names the chapter author and title. Set `booktitle` directly or use `crossref` to a same-file `@book`. Chapters inherit the book title, editors, edition and publication details. Specify chapter numbers, pages and DOIs separately. A chapter can override the editors. A book with only editors can also be cited by its own key.

### Keep an explanation with a floating table

Use `table#results { float: auto; break-after: avoid; }` to keep the following explanation with the table when space permits. If the pair moves to the next column or page, the explanation cannot move ahead of the table to fill the gap. Omit `break-after` when the following prose can be read independently.

## Compose a print style

Pass any SCSS file to `--style`. The layout engine does not consult a venue name.

```scss
@page print { size: 612pt 792pt; margin: 72pt; column-count: 1; font-size: 10pt; }
h1 { font-size: 16pt; margin-top: 20pt; margin-bottom: 18pt;
     typiset-rule-above: 2pt; typiset-rule-above-gap: 8pt;
     typiset-rule-below: 1pt; typiset-rule-below-gap: 6pt; }
author { typiset-author-columns: 3; typiset-author-min-width: 120pt; }
abstract { typiset-label: "Overview"; typiset-label-display: block; }
abstract > field-label { font-size: 12pt; font-weight: bold; text-align: center;
                         margin-top: 18pt; margin-bottom: 6pt; }
keywords { typiset-label: "Topics — "; }
h2 { typiset-number-suffix: period; }
h4 { typiset-run-in: auto; font-style: italic; }
```

Author grids support 1–12 columns and adapt to available width. Set `typiset-affiliations: footnotes` on the title to consolidate authors. Labels accept double-quoted text, `auto` or `none`. Use `typiset-appendix-position: after-references` on the title to move sections marked by `typiset-numbering: appendix` after the bibliography. Specify spans with selectors and `column-span`. Keep structural declarations outside media queries. Author columns and rule dimensions can respond to the target width.

Replace the former `typiset-paper` declaration with the independent properties in the corresponding example. Older documents retain their legacy field for decoding only. Rebuild from source to apply the new style. To bundle an init template, pair `examples/starters/NAME.md` with `examples/starters/NAME.scss` and rebuild. When the local stylesheet is absent, the starter shares `examples/NAME.scss`.
