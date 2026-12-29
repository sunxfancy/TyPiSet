# Fast opening and random page access

[简体中文](PAGING.zh-CN.md) · [Format](FORMAT.md) · [Conditional styles](CASCADE.md)

**Design requirements · pending implementation**. A multi-thousand-page illustrated book must display its first page and directly open any indexed page without decompressing the book or laying out all preceding content. Entry points include page numbers, contents, references and last position. Records below specify logical fields. Wire tags and version numbers remain open.

## 1. A page number belongs to a layout

XML, CSS and Condition describe the document. Indexes are derived. Logical positions combine stable node ID, offset and offset unit. Text offsets fall on cluster boundaries. Table positions include row, cell and continuation. Physical page ordinals start at one. Store printed labels separately to distinguish Roman front matter from Arabic body pages.

| Request | Required path |
|---|---|
| Publication page 2345 | Look up that edition. On a phone, show the original or map its first anchor to the phone layout. Identify the edition. |
| Current page 2345 with index | Seek to the nearest valid checkpoint and replay a bounded number of pages. Explicitly reject out-of-range pages. |
| New size without pagination | Show the first page or content near a known anchor first. Build an exact map asynchronously. Only confirm an exact page after validating prefix counts. Label estimates. |
| Restore bookmark | Use the content anchor. Never reuse another size’s physical page ordinal. |

Every publication profile promising fast exact seeks must ship a page index. Other layouts may use a local sidecar without modifying the publication. Key indexes by content revision, effective styles and conditions, dimensions, margins, columns, scale, fonts and metrics, hyphenation dictionary, language and layout algorithm version at minimum. Invalidate on any change affecting breaks.

## 2. Container and indexes

~~~text
Header       → manifest range, index roots, first-display ranges
Chunk        → kind, ID, offset64, stored length, decoded length, codec, integrity
NodeIndex    → node ID → chunk ID, local offset, ancestor context
Resource     → resource ID → metrics, preview, payload ranges
PageIndex    → layout key, physical ordinal → start, end, checkpoint, dependencies
AnchorIndex  → layout key, logical position → physical ordinal
Checkpoint   → layout key, next page, cursor, continuation state
~~~

- Put a fixed entry point at the front. Page the indexes by ranges and fetch only roots and the search path. Cold opening must not read all leaves, scan the tail or parse all XML. Aim for logarithmic index reads plus bounded replay. Support local seeks and remote range reads. Forward-only delivery must prioritize first-display dependencies and signal waiting when required bytes cannot yet be addressed.
- Compress independently at resumable boundaries. Even long chapters, tables and paragraphs must split. Carry ancestor and inheritance context or reference a shared snapshot. Share CSS sequences, conditions, fonts and images by ID. Fetch intrinsic dimensions, baselines and metrics separately. High-resolution images may replace previews without repagination.
- Share column widths, merged-cell information and repeated headers across table fragments. Track consumed content per cell for split rows. Resolve global contents, indexes, numbering and page references per layout in advance or converge in the background, then publish a consistent index atomically.

## 3. Resuming at any page

1. Validate the header, layout key and page entry. Find the nearest checkpoint at or before the requested ordinal. A text offset alone is insufficient.
2. Restore the next cursor, interrupted paragraphs or tables, hyphenation and bidi context, pending floats, footnotes, counters, running headers and footers, parity, columns and required lookahead results. Shared state may be referenced. Materialize nonlocal decisions when building the index.
3. Prioritize target nodes, effective styles, metrics and visible resources. Replay to the target and verify start and end anchors. Prefetch neighbors only after interaction is possible. Cancel stale work on jumps and evict by byte budget.
4. Check all offsets, lengths, dependency depth, expansion budgets and layout keys. Corrupt indexes must never cause out-of-bounds reads or a wrong page. Discard and explicitly rebuild an invalid index. Report corrupt required content.

## 4. Long-book acceptance benchmark

Build a 3000-page fixture and a 6000-page extension with Chinese, English, bidi text, embedded fonts, high-resolution images, spanning tables, equations, notes, floats and cross-references. Test cold opening on page one, cold direct open on page 2345, last page, sequential reading and 100 seeded random jumps. Also test unseen layouts, restoring known layouts, corrupt indexes and cancellation.

**Provisional budgets, unmeasured**. Use a documented reference desktop, local SSD and indexed profile. Repeat each cold-open case at least 30 times. Target p95 ≤ 500 ms to readable first display, ≤ 750 ms to cold direct page display and ≤ 150 ms for random jumps after opening. Space checkpoints at most 8 pages apart, replaying at most 7 preceding pages. Record full-resolution completion separately. Publish hardware, cache clearing method, profile and fixture. Measure mobile and network separately.

Use full sequential layout as the oracle. Compare content ranges, breaks, coordinates, links, notes and table continuations per page. Report index size, bytes read and decompressed, pages replayed, peak memory and cache hits. Doubling book length must not make I/O or memory for the same page scale proportionally with the book. Blank, skeleton or incorrect pages do not count as displayed.
