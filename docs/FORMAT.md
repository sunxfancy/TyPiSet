# TyPiSet adaptive document format draft

[XML + CSS + Condition](CASCADE.md) · [Fast opening and random page access](PAGING.md)

[简体中文](FORMAT.zh-CN.md) · [Project](../README.md) · [Markdown](MARKDOWN.md) · [Source grammar](PARSER.md)

**Draft 0.1 · Architecture and acceptance requirements**. Draft and binary versions are independent. Sections 1–4 define the target contract. MUST marks an acceptance condition and SHOULD a recommendation. Section 5 records current behavior. Section 6 lists open decisions. This draft assigns no new wire version and changes no files on disk at runtime.

## 1. Compile once and distribute independently

**An offline reader given only the binary document MUST be able to lay it out at every supported target size.** The same artifact connects the compiler to the layout engine, travels to readers and opens directly. Opening it MUST NOT require sources, a transient event stream or previously rendered pages.

1. **Build** reads Markdown, XML, SCSS, metadata and domain packages. C++ and build-time JS validate semantics, number objects, resolve references, evaluate styles and package resources. Target-dependent choices MUST survive as verifiable data rules.
2. **Document boundary** admits declarative data only. A file MUST NOT contain executable scripts, JS bytecode or rules requiring build-time callbacks. Source listings displayed in a paper remain inert data.
3. **Layout** takes the document and target parameters, chooses rules and computes lines, columns, pages and drawing positions. Readers MUST NOT require QuickJS, Sass, author-local paths or the network.

## 2. Required document information

| Information | Invariant across devices |
|---|---|
| Semantics and order | Preserve section hierarchy, prose, equations, tables, captions, references and their relationships. Columns MUST NOT change logical order. |
| Identity and references | Addressable objects MUST have document-unique IDs stable under reflow. Bookmarks and annotations attach to content. Page numbers or coordinates alone are insufficient. Numbering and reference targets remain stable. |
| Normalized styles | Preserve reader-interpretable properties, units and conditions. Resolve target-independent cascading during the build. |
| Layout constraints | Preserve general reflow rules and target-specific profiles. Equivalent representations of a wide table, formula or figure may share a semantic ID. |
| Resources | Required fonts and metrics, images, math and drawing data MUST travel with the document or be supplied by reader resources explicitly defined by the format. Missing requirements MUST be reported. |
| Navigation and versions | Readers MUST be able to identify the version, locate content and resources and determine required capabilities. Content IDs are independent of byte offsets. |

## 3. Using the same document

### 3.1 Streaming and compression

The following proposed read requirements describe observable behavior. The byte layout remains open.

- **Sequential input**. Readers MUST accept arbitrary input fragments, including splits within lengths and multibyte characters. Incomplete input waits for more bytes. Missing required bytes indicate truncation only at end of stream.
- **On-demand access**. Seekable input SHOULD support indexed retrieval of a chapter and its dependencies without decompressing all text. Forward-only readers may buffer dependencies or defer layout. Global contents, references and pagination may take multiple passes.
- **Compression**. Independently decodable chunks and shared resources SHOULD reduce size. Logical order and IDs MUST survive. Measure file size, bytes read for first display and for a jump, and peak memory together.
- **Untrusted input**. Before allocation or decompression, readers MUST check lengths, offsets, counts and integer overflow. Bound cumulative expansion and nesting. Reject unknown required features, duplicate IDs and unresolved required references. Only explicitly optional extensions with verifiable boundaries may be skipped.

### 3.2 Target profiles and output

Readers MUST apply the author’s profile on an exact page match and reflow other supported sizes using general rules. Identical document, target, fonts, layout rules and engine version MUST produce consistent line breaks, page breaks and anchor positions. Use a declared alternative or report a layout problem when content cannot fit. Never silently omit content.

For example, `@page 595 842 48 2 12` requests two columns, 48 pt margins and 12 pt type at `595×842 pt`. An unspecified `320×640 pt` target may use one column. Figure 3 MUST resolve to the same figure even when its page number changes.

Native readers open the document directly. PDF freezes one target layout. HTML and EPUB exporters SHOULD preserve semantics, order and references and report rules the destination cannot express. Third-party pagination may differ.

## 4. Acceptance scenarios

Use this checklist for a target release. Record the fixture, reader version, platform and result for each case.

| ID | Procedure | Pass condition |
|---|---|---|
| A1 | Build a bilingual paper with equations, figures, references and JS-generated content. Copy only the document to an offline standalone reader. | All content displays without sources, installed author fonts or build tools. |
| A2 | Switch between both sizes in §3.2 and back, following the same reference. | Restored columns reproduce line and page breaks. Narrow layout preserves order, numbering and targets. |
| A3 | Feed identical bytes whole, individually and in random fragments, then signal EOF. | Semantics and layout agree. Truncating a required record yields a clear error. |
| A4 | Jump to the final chapter from a cold start and record byte ranges and expansion. | Only the index, necessary shared state, target content and dependencies are needed. Unrelated chapters stay compressed. |
| A5 | Inject invalid lengths, duplicate IDs, missing assets, unknown required features and excessive expansion. | Fail within budget with a reason. No crash, code execution or silent partial success. |
| A6 | Export one document to PDF, HTML and EPUB and reopen historical fixtures. | PDF follows the selected profile. Other exports preserve semantics and references. Historical fixtures remain readable. |
| A7 | Cold-open page 2345 of a 3000-page illustrated book and compare with full layout. | Use the indexed profile and required ranges only. Figures, tables, notes and page boundaries agree. See the long-book benchmark. |

## 5. TYPS implementation baseline

This snapshot refers to commit `101acd5`. Current commands use `.typs`. This implementation summary is insufficient on its own to implement a compatible binary codec.

- The [data model](../include/typiset/typiset.hpp) stores profiles, ordered blocks, an article flag and fonts in `Document`. Blocks may carry formulas, images, components, appearance and links. Component anchors exist. General annotation addressing for arbitrary content ranges remains unspecified.
- The [codec](../src/format.cpp) begins with four `TYPS` bytes and a little-endian 32-bit version. The writer selects a version by features. The reader accepts v1–v13, reads the article flag, fonts, profiles and blocks as applicable and rejects trailing data. Limits are 256 profiles and 100000 blocks. `encode` and `decode` use complete byte strings. Container compression, a chapter index and incremental input are absent.
- [Profile selection](../src/layout.cpp) accepts width and height each in 120–20000 pt. Exact matches win. Otherwise use one column, 12 pt type, zero binding gutter and `min(36, width / 12, height / 12)` pt margins with integer division.
- The [CLI](../src/main.cpp) exports PDF. HTML and EPUB exports and full acceptance coverage remain targets.

v14 extends this baseline with conditional declarations on text blocks. See the cascade specification above. The [v15 book container](BOOK.md) adds independently compressed chunks and page indexes around the reflowable document. See the reader guide for random access and cache limits.

## 6. Open decisions

A future encoding proposal should define chunk boundaries, index placement, compression and budgets, forward dependencies, stable IDs and text ranges, rule precedence, font fallback and compatibility. Include minimal binary fixtures, malformed samples and measurements from §4. The earlier `.tps` spelling and current `.typs` usage remain to be reconciled. This draft mandates neither a rename nor a particular internal parser event API.
