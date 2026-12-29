@article
@page 595 842 48 2 11
@page 320 600 22 1 12

# Preserving Reading Order Across Page Sizes
@author TyPiSet Research Notes
@affiliation Document Engineering Series  /  Technical Note 01
@abstract A paper can fit a journal page and still be difficult to read on a phone. This note describes a reproducible check for two properties of a responsive paper. The order of paragraphs must survive a change in the number of columns, and each citation must still identify the same source. We use a single compiled document and compare two renderings.
@keywords document layout, reading order, responsive typography

## Introduction

When a reader zooms in on a fixed page, the end of a line can disappear beyond the edge of the screen. Reading the next line then requires a horizontal gesture. A narrower measure avoids that gesture, but moves the boundaries of columns and pages.

A change in line breaks can be harmless. A change in the association between a claim and its reference is more serious. Our test treats the sequence of blocks as the unit of comparison. The use of a separate logical structure follows a familiar distinction in document engineering [@pdf].

## Method

### Source preparation

We assign identifiers to references before layout. The first appearance of an identifier determines its number. A second occurrence of the same identifier reuses that number even if it appears on a different page.

The title, author and abstract use the full width of the first page. A section heading starts the narrower text area. This transition provides a useful point at which to check that the second column starts below the abstract.

### Line and column breaks

The renderer accumulates glyph widths until the next word no longer fits. It then distributes a limited amount of space between words. The paragraph algorithm described by Knuth and Plass [@lines] provides a basis for comparing this local decision with a global one.

The page builder prefers to keep a heading with its opening lines. On the final page it searches for a shorter column height that still accommodates all remaining text. These decisions change positions without changing the sequence of paragraphs.

## Verification

Read both exports in column order. Ignore the page numbers and normalize whitespace at line endings. Compare the resulting words, then inspect every reference number. A match in word count alone cannot detect a pair of transposed paragraphs.

Next, check that the bibliography follows the last section. Its entries should be ordered by first citation. For example, this second mention of the PDF specification [@pdf] must retain the number assigned in the introduction.

## Limitations

This check covers the order of plain text. It cannot establish the accessibility of a tagged PDF, the legibility of an equation or the correct association of a figure with its caption. Each requires a separate test.

@ref lines D. E. Knuth and M. F. Plass. Breaking paragraphs into lines. Software: Practice and Experience, 11(11), 1119-1184, 1981.
@ref pdf ISO 32000-2:2020. Document management - Portable document format - Part 2: PDF 2.0.
