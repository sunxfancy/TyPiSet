# TYPS v17 · Chunked books and page indexes

[简体中文](BOOK.zh-CN.md) · [C++ API](../include/typiset/book.hpp) · [Benchmark](../tests/book_benchmark.py)

## Build once and seek across profiles

~~~sh
typiset build examples/cascade.md demo.typs --style examples/cascade.scss --index 320x600 --index 595x842
typiset indexes demo.typs
typiset export demo.typs first.pdf --target 320x600 --format pdf --page 1
typiset export demo.typs full.pdf --target 361x600 --format pdf
~~~

The compiler limits the cumulative size of equation drawing paths to 12 MiB by default. For a math-heavy book, use `typiset build INPUT.md OUTPUT.typs --math-budget-mib 128` or set `CompileOptions::math_budget_mib` to an integer from 1 to 512. Each occurrence counts toward the limit. Total memory usage can be higher.

The CLI writes v17 by default. Explicit targets select the indexed layouts. Otherwise, all declared profiles are indexed, falling back to 595×842 pt. Keys use full page dimensions. Pages start at 1. `indexes` prints dimensions and page counts. `--page` rejects an unindexed size or out-of-range page. Single-page PDFs omit links to other pages. The reader API retains original link data.

Without `--page`, export reads the reflow data and lays out the full book. This supports new sizes and v1–v14 plus v16 files. The standalone reader executes no JS or SCSS. Indexed pages use per-page display lists generated at build time, including images, tables, equations, glyph positions and folios. No previous pagination state is needed. Each extra indexed size costs build time and storage.

## Search and merge

Use `upgrade` once for v15 input. New builds already include the index. For stable identity across edits supply a document ID and a distinct revision per update. Without explicit IDs, a deterministic content fingerprint supplies missing values. Identical inputs can then coalesce. Explicit anchors give stable node keys. Unanchored blocks use revision-local ordinals.

~~~sh
typiset upgrade old.typs converted.typs
typiset build examples/article.md article.typs --document-id article --revision 1
typiset merge library.typs converted.typs article.typs
typiset merge combined.typs library.typs article.typs
typiset search combined.typs "research"
typiset shelves combined.typs
typiset search combined.typs "research" --shelf 0 --shelf 1
~~~

Run `shelves` to list local shelf numbers, child shelves and direct members. The last shelf is the root. Repeat `--shelf` to search the union of subtrees in publication order. Each revision appears once even when shelves overlap. Omitting the option searches the entire publication. Check shelf numbers again after merging.

Search matches literal substrings within a block, folding ASCII case. Output columns are document ID, revision, node key, start and exclusive end in UTF-8 bytes. Every unique revision is searched once. Search covers block text, including captions, without OCR or formula source indexing. Merged libraries support search, further merging and [C++ object access](../include/typiset/publication.hpp). Page export and compiler-tree access use the original single book.

New libraries support up to 16384 distinct revisions subject to the 8 MiB root and one million frame limits. Up to 256 revisions use `TYPSNAP2`. Larger outputs use `TYPSNAP5` and require an updated reader. Existing `TYPSNAP3` and `TYPSNAP4` libraries can still be read and merged. All three segmented formats store a list between the revision and shelf tables with one entry per 256 revisions in order. Each entry is the first physical frame ID plus one, or zero for no bitmap.

`TYPSNAP3` uses one `INV6` frame per indexed shard. `TYPSNAP4` splits each indexed shard into 128 consecutive `IPG6` frames ordered by hash bucket. Each page starts with the four-byte tag and zero-based shard and page numbers (two little-endian u32 fields). Each group of eight revisions contributes 512 bytes in order, or 504 bytes on the last page. The `IPG7` pages in `TYPSNAP5` keep the header layout and page boundaries and store each bucket’s group bytes together. Only pages needed by queries passing shelf and trigram filters are loaded. Each expanded page occupies up to 16 KiB plus its 12-byte header and stays cached until the reader closes.

New revisions with at least 4096 bytes of block text contribute to an inverted six-byte gram bitmap. In v17 and `TYPSNAP2`, an unreferenced frame immediately before the root directory denotes the optional `INV6` frame. Each group of eight revisions occupies 65528 bytes, one byte per hash bucket with earlier revisions in the low bits. Queries of at least six UTF-8 bytes load and cache applicable bitmap frames on demand. The reader intersects postings for consecutive six-byte windows in the first 64 bytes. Collisions produce extra candidates that require exact verification. Shorter queries use the trigram filter alone. Merging remaps bits and copies compressed objects without parsing bodies. Missing columns from older libraries or small revisions act as all ones.

The standard search segment is `BLK1`. The tag precedes a positive varint block count. Revisions below 32 KiB of text or containing one block use direct text verification. Otherwise whole blocks accumulate into groups of at least 8 KiB except for the final group. Each group stores its exclusive block end and a 1024-byte trigram filter. Literal search or KMP verifies candidates within each original block, reading only the frames covering text and skipping separate attachments.

Long Chinese revisions may use `HOT1`, which requires an updated reader. Revisions of at least 64 KiB with at least half their UTF-8 bytes in U+3400–4DBF or U+4E00–9FFF qualify. Rank single Han characters and overlapping within-block pairs separately by descending frequency and then descending code point sequence. Consider at most eight per category with at least 64 occurrences. Reserve at most 7% of source bytes for shared block lengths and postings. Singles may use up to three quarters of the remaining budget after overhead. Skip whole lists that do not fit. If none fit, keep `BLK1`.

After the block count, `HOT1` stores the term count, length table byte size, block byte lengths and term entries. Each entry contains the first scalar plus one (1 for a single), the final scalar, the posting byte size and positive gaps between global UTF-8 start offsets from an initial -1. All integers use positive varints. Exact listed queries map directly to block offsets. Other queries verify the source using group filters of 512 bytes for trigrams and 256 bytes for six-byte windows, starting only at UTF-8 scalar boundaries. Each reader caches up to 16 expanded hot segments within 2 MiB.

The reader still supports old `POS1` positions. Merging retains old segments. Rebuild from source for full savings. Duplicate revisions must agree on compressed source objects, manifest, keys and trigram filter. The first derived search segment wins.

## Search benchmark

Run a Release build from the source root. With no arguments the benchmark samples the English architecture document to generate 64 KiB per synthetic book and merges shelves of 16 into libraries of 16, 128 and 1024 books. The `--large` run uses 10000 books of 16 KiB each and measures the first shelf on a separate reader before searching the whole library. Alternatively pass a publication and query strings. On the same reader, first_ms captures the first run of each query including any lazy index load. first_bytes and first_expanded give logical read and expanded byte counts for that run. median_ms covers the next 11 runs. merge_ms includes reading and encoding but excludes writing the output file. Opening is timed separately and queries exclude terminal output. In this benchmark limit=0 visits every hit. The last run supplies frame counts and logical bytes read including node keys. The OS file cache may be warm.

~~~sh
cmake --build build --target typiset_search_bench
build/typiset_search_bench
build/typiset_search_bench --large
build/typiset_search_bench combined.typs "research" "index"
~~~

## Read matching passages

Run these commands on a v17 book or a merged library. Preview prints the lines intersecting the viewport in points. Use `--pdf` to paginate the entire selection.

~~~sh
typiset read library.typs topic "research" --target 320x600 --top 0
typiset read library.typs compare "research" --target 840x600 --pdf compare.pdf
typiset read library.typs evidence "research" --target 595x842 --pdf evidence.pdf
typiset read library.typs topic "research" --target 480x720 --html reader.html
~~~

Open `reader.html` and click text to inspect its origin. The source menu controls what a click reveals. A separate progress menu controls what scrolling or clicking saves to browser localStorage. Reopen the same path to restore. Clearing keeps the preference, while turning tracking off also stops saving. Use a local HTTP server if the browser restricts file storage. HTML wraps at the target width and displays inline math and images.

### Limit source tracing

~~~sh
typiset build paper.md paper.typs --trace source
typiset read paper.typs topic "research" --target 480x720 --html reader.html --trace source
~~~

The export option `--trace` caps both the embedded location metadata and menu choices. Each level includes the preceding levels. Changing the menus only affects display or saved progress. Export again at the intended limit before sharing.

| Export limit | Additional information |
|---|---|
| `revision` | Document and revision |
| `section` | Nearest heading and section key, or document root |
| `block` | Block key |
| `line` (default) | UTF-8 byte interval of a rendered line within its block |
| `source` | Markdown filename and one-based source line |

Source tracing starts with a book compiled with `--trace source`. The IR root stores the filename and block byte ranges mapped to lines, without directory paths or another copy of the manuscript. A click distinguishes consecutive plain text lines joined into one paragraph. When inline markup or macro expansion prevents direct mapping, the inspector labels the block start instead. Script changes that cannot be verified have no exact mapping.

Topic groups by source revision. Compare uses shared anchors or unanchored match order. Evidence shows source keys, byte ranges and link targets. See [query views](ARCHITECTURE.md#41-query-driven-reading-in-c) for scope.

## Select, pin and republish

~~~sh
typiset build examples/math.md math.typs --document-id math --revision 1 --trace source
typiset build examples/figures.md figures.typs --document-id figures --revision 1 --trace source
typiset merge library.typs math.typs figures.typs
typiset library library.typs reader.html
~~~

Filter by shelf or text, create personal shelves, change type size and add notes. Expand passages in reader.html and choose 加入选段. Download the plan in selection order with 下载选段计划. The browser keeps progress, shelves, picks and notes in localStorage per path. Export notes as JSON before moving the page. Use local HTTP if file storage is restricted.

The HTML contains **all library content** even when filtered. Use small collections (128 MiB output ceiling). To share selections, publish a separate book first. HTML uses browser fonts, vector math, canvas images and simplified table cells. Use the book PDF for precise page geometry, complex tables and footnotes.

Alternatively save this plan for the sample books as selection.typlan.

~~~text
TYPLAN1
item density math 1 block/5 0 1 "" ""
item image figures 1 block/4 0 1 "" ""
after density
~~~

~~~sh
typiset pin library.typs selection.typlan pinned.typlan
typiset read-plan library.typs topic pinned.typlan --target 480x720 --html selected.html --trace source
typiset publish library.typs pinned.typlan course.typs course 1
typiset extract-plan course.typs restored.typlan
typiset export course.typs course.pdf --target 595x842 --format pdf
typiset merge next.typs course.typs library.typs
~~~

- Each item gives ID, document, revision, node, subtree flag, ancestor flag, comparison group and case-sensitive substring filter. Flags take 0 or 1. Strings use C++ std::quoted escaping. Plans have an 8 MiB limit.
- Repeat after ID or require NAME DOC REV NODE under an item. Bind empty revisions by appending document/revision pairs to pin or publish, e.g. math 1 figures 1. Pinned plans require their original library. Missing context, cycles and empty views stop output.
- read-plan supports all three projections. Publishing follows logical order. Review included ancestors, context, whole tables and panel groups, transitive internal link destinations and embedded source fonts before distribution. Anchors are renumbered. Links resolve to the first occurrence. The first source supplies page profiles.
- The standalone v17 book supports search and reflow. Its IR records selected passages and provenance with the bound plan on the root. Keep the single book for plan extraction. Increment the revision whenever content or provenance changes.
- Traced builds and editions append an optional SRC1 key-table extension carrying per-block source identity, filename and ranges. Use an updated reader. New merges retain these mappings. Rebuild older IR-only traced books before merging. Mixed libraries report missing mappings per passage. Source-level export needs at least one mapped match. Check filenames and plan metadata before sharing.

## Memory and persistence

~~~cpp
#include <typiset/book.hpp>

void inspect(const std::filesystem::path& path) {
    typiset::BookReader reader(path);
    const auto root = reader.node(0);
    const auto first = reader.flow_line(0);
    const auto target = reader.indexes().at(0).target;
    const auto page = reader.page(target, 1);
    const auto io = reader.stats();
}
~~~

- `encode_book(ir, doc, {.targets = targets})` expects matching `compile_ir()` and `lower_ir()` results. `ir()` restores the complete compiled snapshot including ordered XML elements, attributes, text, inline nodes, matched base styles, ordered conditional declarations, flow, prefixes, optional line payloads and stylesheet profiles. Original Sass variables, selector source, JS and build callbacks are excluded. Recompiling the snapshot still requires build inputs such as external image paths. Reading and reflow use embedded resources.
- `document()` or `decode(bytes)` loads the reflowable `Document`. Legacy `encode(Document)` preserves v1–v14 behavior and writes v16 when an inline span carries color or underline. It lacks the source tree and cannot rewrite v17 losslessly. Standalone reflow documents use v17 for image pivots and reference dimensions and v18 for drawing backdrops. Readers inspect the 12-byte prefix to distinguish a v17 document flag from a book chunk count. Object manifests use OB18 when these fields are needed and otherwise retain OB16.
- `node()` and `flow_line()` use zero-based indices and cache one group each. `page()` fetches just the requested display list plus the cached document font bundle when needed. `stats()` counts cumulative bytes requested, bytes expanded and chunks. Physical I/O depends on filesystem read-ahead and caching.

## File layout

~~~text
header (24 B)  = "TYPS" | u32(17) | u32(count) | u64(directory) | u32(check)
data           = independent Zstandard frames
directory      = count × [u32(id) | u64(offset) | u32(stored) | u32(raw) | u32(check)]
manifest       = last frame, id = count - 1
page chunk ID  = profile.first + physical_page - 1
entry offset   = directory + 24 × chunk_ID
~~~

Integers are little-endian. The header check is 32-bit FNV-1a of its first 20 bytes. Each entry check XORs the hash of its first 20 bytes with that of the compressed frame. This detects accidental damage and does not authenticate publishers. Frame order is groups of 128 XML nodes, groups of 128 flow lines, publication frames (keys, objects, manifest, search segment and directory), optional font bundle, contiguous display lists per profile and the final manifest. The manifest records node and line counts, reflow start and count, font bundle ID, stylesheet profiles and each indexed size, first chunk and page count.

The format requires a seekable file. Opening reads the header and manifest without scanning the directory. A page lookup needs one fixed-size entry and its frame. Forward-only live input, background indexing at new sizes and arbitrary cross-profile bookmark mapping remain open. Builds still paginate each indexed target in full. Caps are 32 MiB per expanded frame, 128 MiB for the IR, 256 MiB for reflow data, 8 MiB for body text and 8 MiB per RGB image with 192 MiB in aggregate.

## Measurement

~~~sh
python tests/book_benchmark.py build/Release/typiset.exe build-reader/Release/typiset.exe --blocks 5000
python tests/book_benchmark.py build/Release/typiset.exe build-reader/Release/typiset.exe --blocks 10000
~~~

Windows, MSVC Release, standalone reader and PyMuPDF. Fixtures use repetitive English paragraphs, a table every 100 paragraphs and the same PNG every 250. Each query launches a process, opens the book and exports one PDF page with OS caching enabled. Run 30 trials each for first, designated and last pages plus 100 seeded random jumps. Check text and pixels of 103 pages per book against full export. Compression and latency do not predict photo books, other platforms or cold storage.

| Pages | Bytes | Page 1 p95 | Page 2345 p95 | Page 2345 requested bytes | Random p95 |
|---:|---:|---:|---:|---:|---:|
| 3147 | 1481273 | 11.13 ms | 8.55 ms | 476 | 11.88 ms |
| 6294 | 2981189 | 10.30 ms | 8.74 ms | 476 | 10.37 ms |

## Two indexes with an embedded font

Append `--dual --font NotoSerif.ttf` to the 5000-block command. Each single-page export must read exactly three chunks (manifest, page and font bundle). Each target gets 103 text and pixel comparisons with its full export. The synthetic book above measured 24,638,660 bytes with the test font. Each latency includes a new process and PDF export with OS caching enabled. These are sample results, not thresholds.

| Target | Pages | Windows random p95 | WSL Linux random p95 | Page 2345 requested bytes |
|---|---:|---:|---:|---:|
| 300×420 | 4018 | 14.81 ms | 2.01 ms | 10377 |
| 240×360 | 5736 | 14.03 ms | 1.71 ms | 7731 |

### Page cache

Each reader retains up to 32 recently used page records within a default 4 MiB budget across all indexed sizes. `set_page_cache_bytes(0)` clears and disables retention. Hits decode directly from cached bytes. Returned layouts remain independent after eviction. `stats().page_hits` counts cumulative hits. `cached_pages` and `cached_page_bytes` describe current uncompressed display lists, excluding fonts, container overhead and returned layouts. Rebuild C++ clients for the extended `BookIO` structure.

### Continuous navigation

Build the optional probe with `cmake --build build-reader --config Release --target typiset_navigation`. Append `--navigation build-reader/Release/typiset_navigation.exe` to the dual-index command (use `build-reader/typiset_navigation` for single-configuration Linux builds). Each cache setting runs in a fresh process. It alternates sizes for eight pages each, then retraces the window. The timer covers `BookReader::shared_page` only. Process peak resident memory includes the harness. PDF rendering and export run separately.

The table reports the original editable `page` baseline at `4a4ba9c`. In that dual-index sample, 9,754 return visits hit the cache. Requested bytes fell from 48,892,560 to 24,449,554. Peak cached payload was 2,460,381 bytes. These results depend on locality and OS caching.

| Platform | Cache MiB | Forward P95 µs | Back P95 µs | Process peak KiB |
|---|---:|---:|---:|---:|
| Windows | 0 | 67.1 | 65.8 | 7396 |
| Windows | 4 | 69.0 | 47.1 | 8460 |
| WSL Linux | 0 | 52.6 | 51.9 | 6292 |
| WSL Linux | 4 | 56.0 | 38.9 | 8200 |

For read-only navigation use `reader.shared_page(target, number)`. Its `Layout::fonts` stays empty. Access the immutable bundle with `layout.font_resources()`, which also works for ordinary layouts. Pages retain the bundle after eviction or reader destruction. Use `reader.page` for an independent editable font vector. The indexed CLI and navigation probe use `shared_page`. Recompile C++ clients for the extended `Layout`.

### Retaining 32 Chinese pages

Run `python tests/retained_fonts.py COMPILER NAVIGATION FONT` with PyMuPDF, the two executables above and a Chinese font. The synthetic text cycles through 4096 distinct ideographs. Each interface runs in a separate process with page caching disabled. The probe records process peak memory before exporting all 32 retained layouts. The test compares each pair of PDFs byte for byte and checks for extractable Chinese text.

| Platform | Font | Editable peak KiB | Shared peak KiB |
|---|---|---:|---:|
| Windows | Noto Serif SC | 60808 | 8716 |
| Windows | Source Han Sans CN | 75592 | 9536 |
| WSL Linux | Noto Serif SC | 60864 | 8080 |
| WSL Linux | Source Han Sans CN | 75536 | 9056 |

The standalone reader also links the HarfBuzz subset library. When a PDF uses glyphs from a large embedded font (at least 256 KiB) and its combined nominal and shaped entries cover less than half the nominal glyph count, the exporter tries a smaller font with stable glyph IDs. It keeps the original bundle on failure or if no space is saved. The 32-page test compares text and pixels against full export. On Windows the Noto Serif SC first page shrank from 1,672,524 to 114,599 bytes. TYPS storage is unchanged.

Add `--math` to the retained-font test to check selectable math alongside shaped Chinese text. Only referenced font resources are embedded. A compact character map includes the nominal glyphs used for formula selection.
