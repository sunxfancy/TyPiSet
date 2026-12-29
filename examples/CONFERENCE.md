# Conference papers

[简体中文](CONFERENCE.zh-CN.md) · [All examples](README.md)

Use these working papers to draft and inspect a manuscript. Follow the specific venue's current instructions for submission. Authors, affiliations and data are illustrative.

| Template | Paper | What to inspect |
|---|---|---|
| [IEEE conference](ieee.scss) | [Sizing a Sensor Buffer](ieee.md) | Numbered equations and linked proof, algorithm, table and chart sharing one dataset |
| [ACM sigconf](acm.scss) | [Preserving a Narrow Peak](acm.md) | CCS and citation blocks, a Python listing, cropped panels, equation and results |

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

1. Keep imports before `@article`. Use one title, followed by the author, affiliation, abstract and keyword fields. Replace the contact addresses and repeat affiliation lines as needed.
2. Keep identifiers stable across edits. Add section IDs with `{#method}` and cite package objects with `[#sizes]`. The example references use numeric citations in first-use order. Use [the citation example](citations.md) for BibTeX.
3. Adjust the numeric parameters in the opening `@use` for body size, Letter margin, title size and indent. Set page profiles in the shared partial. Avoid duplicating the same dimensions in manuscript `@page` directives.
4. For ACM replace the `concepts` element with terms selected from the [ACM Computing Classification System](https://www.acm.org/publications/class-2012) and update `publication` with the assigned publication data. Check both the byline and the self-citation block before anonymous review.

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
