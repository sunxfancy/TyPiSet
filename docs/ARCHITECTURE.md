# TyPiSet architecture for adaptive reading and publishing

[简体中文](ARCHITECTURE.zh-CN.md) · [Direction](DIRECTION.md) · [Current format](BOOK.md) · [Documentation](README.md) · [C++ module map in Chinese](MODULES.zh-CN.md)

**Design and implementation.** Section 2 retains historical baseline 7ee0fa9. See [Book](BOOK.md) for current commands, formats, saved views, library tracing and publication. Individual sections identify implemented contracts.

**Acceptance scenario.** Merge library A containing manual M and report R with library B containing the same revision of M and textbook T. Remove both inputs and disconnect the network. Readers can open M through either shelf, search finds M once, and a view shows instructions from M beside explanations from T and plots from R. Each occurrence links back to its source. An extracted standalone textbook can join another library. This round trip exercises identity, compression, indexing and reading together.

## 1. System overview

The diagram shows the proposed architecture. Solid arrows carry data. Dashed arrows carry optional suggestions and reader feedback. Ordinary Markdown can reach the default view directly from memory. Persistence, cross-book search and reuse of precomputed pages use the publication services.

```mermaid
flowchart TB
  subgraph author["Authoring and compilation"]
    A["Markdown · XML · Native DSL"] --> C["Compiler · parsing, styles, references and diagnostics"]
    B["Quarto adapter · visual editor"] --> C
    P["Sass · JS packages"] --> C
  end
  C --> D["Document snapshot · tree, reading order, relations, resources"]
  subgraph library["Publication and library services"]
    S["Composable storage · objects, collections, revisions"] --> L["Library snapshot · resolve references"]
    I["Index builder · structure, text, relations"] --> S
    L --> Q["Query · selections and coverage"]
  end
  D --> S
  D --> I
  D --> V
  Q --> V
  L --> V
  AI["Optional model · proposed links and plans"] -.-> V
  V["View engine · select, embed, expand context, order"] --> LV["Logical view · occurrences, groups and relations"]
  LV --> E["Layout engine · flow, grid and spatial layout"]
  LP["Layout policy and spatial bounds"] --> E
  M["Output target"] -->|Capabilities| E
  M --> Bk["Output backend"]
  E --> DL["Display list · glyphs, paths, images, clips"]
  DL --> Bk
  E --> F["Fragment map · source ranges and geometry"]
  L -->|Indexed page| DL
  Bk --> PDF["PDF or print"]
  Bk --> R["Reader runtime · native or WebAssembly"]
  F --> R
  R -.->|Change task| V
  R -.->|Resize or change type| E
```

For example, opening a technical report follows the author's sequence. Switching to “compare two GPU generations” asks the view engine to select evidence again. Narrowing the window changes only layout. An indexed print page can supply drawing records directly. Legacy pages without fragment maps retain their existing navigation capabilities.

Sections 2–6 cover the baseline, compilation, document, view, layout and reading. Sections 7–11 describe the storage and indexes behind those paths. Section 12 sets migration and acceptance gates.

### 1.1 Choose view, layout and output medium independently

**A conventional printed book combines a linear view, sequential pagination and paper.** The same linear view can scroll continuously. One paginated result can serve preview and print. A cross-document comparison can also be paginated for paper. Paper constrains printable area and static representation. The document has no intrinsic page count.

```mermaid
flowchart TB
  D["Document snapshot"] --> V["View engine"]
  VP["View choice · linear, topic, comparison, graph"] --> V
  V -->|LogicalView| L["Layout engine"]
  LP["Layout policy · flow, grid, spatial"] --> L
  M["Medium · paper, screen, e-ink"] -->|Bounds and capabilities| L
  L -->|LayoutResult| B["Backend · print, PDF, interactive canvas"]
  M -->|Backend choice and paint settings| B
  B --> O["Presentation"]
```

| View selects and relates content | Layout arranges space | Medium and output path |
| --- | --- | --- |
| Author sequence | Continuous single column | Phone screen |
| Author sequence | Sequential pages | E-ink display or print via PDF |
| Metric pairs from two reports | Synchronized columns or stacked pairs | Interactive screen |
| The same metric pairs | Paginated grid with repeated headers | Paper or on-screen proof |

Views specify content, groups, relationships and required order without coordinates. Layout maps those semantics to fragments and geometry. Backends consume drawing records. PDF is a persistent output format and paper is a physical medium. Layout uses explicit capabilities without inspecting a device or calling a backend.

## 2. Implementation baseline and migration boundaries

| Entry | Current behavior | Migration boundary |
| --- | --- | --- |
| [CMake](../CMakeLists.txt), [compiler](../src/compiler.cpp) | `typiset_compiler` produces a snapshot and layout input through `compile_ir` and `lower_ir`. `TYPISET_READER_ONLY` links the CLI to `typiset_engine` alone | Preserve entry points. Reading needs no JS, Sass, Quarto or model runtime |
| [Public types](../include/typiset/typiset.hpp), [layout](../src/layout.cpp), [article path](../src/typeset.cpp) | `DocumentIR` holds nodes and a primary reading sequence. `Document` holds blocks and fonts. Simple text and rich articles follow separate paths. Articles usually break lines at column or full width before pagination | Preserve both paths in the default view. Record source mappings explicitly since nodes and blocks need not correspond one to one |
| [BookReader](../include/typiset/book.hpp), [encoding](../src/book.cpp), [records](../src/book_records.hpp) | v15 has a 24-byte header and 24-byte entries. It groups nodes and flow records by 128, slices reflow data at 256 KiB and stores fonts and target pages separately. Zstd level 3, 32 MiB per decoded chunk, 1,000,000 entries maximum | Keep legacy decode and direct page access. Replace whole-book string accumulation in `Writer` with bounded streaming output for libraries |
| [Editing session](../include/typiset/article_session.hpp), [pagination cache](../src/pagination_memo.hpp) | Paragraph measurements and page plans can be reused. Structure, resource or numbering changes require a new session. An unindexed size still needs full reflow | Measure incremental editing, indexed page access and full-text retrieval separately |

### 2.1 First implementation after the baseline

[LogicalView](../include/typiset/view.hpp) owns a validated snapshot. Original views retain rich pagination. Ordered selections still require simple ASCII text. Original continuous views support embedded fonts as described in section 5.1. C++ indices are local and zero-based. Continuous lines carry source byte ranges. The CLI prints intersecting lines in points using one-based block numbers. It decodes the full document and scans to the viewport bottom, retaining only visible lines. The full continuous API retains all lines. No wire changes.

`LogicalView::compose` interleaves blocks from original views and shares their snapshots. Continuous fragments identify the source, block, occurrence and byte range. Pagination uses the profile of the first input. Repeat `--source` to add inputs. CLI references use one-based `source:block` with source 1 as the default. Each input is fully decoded.

On either `LogicalView` or `ResolvedView`, `select_occurrences({2, 0, 2})` takes the third, first and third entries of the current view. Each selection restarts occurrence numbering at zero and preserves source indices, original block numbers and the first document’s pagination profile. `ResolvedView::reference` retains the original document, revision and node identity. Single-source `select` always addresses original block numbers.

```sh
typiset preview plain.typs --viewport 320x200 --top 0
typiset preview plain.typs --viewport 320x200 --top 0 --blocks 3 1 3
typiset preview plain.typs --viewport 320x200 --top 0 --source other.typs --blocks 2:1 1:1 2:1
```

## 3. Module boundaries and lifetimes

The document core defines content, styles, relations, resources and diagnostics. The compiler records many-to-many mappings from source ranges to nodes and nodes to blocks. Storage implements read-only object lookup and byte ranges. Indexing consumes the same snapshot. Views depend on a content resolver. Layout never invokes search, filesystem or model services. The original in-memory view can go straight to layout.

Each query pins a read generation with shared ownership of file handles, directory roots and immutable resources. Cursors and views retain snapshot handles. Eviction must leave returned fragments valid. Pin decoded buffers for the lease or copy the needed ranges. Share only immutable data across threads. One writer publishes a new generation while current readers retain the old one. Keep personal annotations, progress, preferences and model credentials in the workspace.

### 3.1 Identity and references

| Identity | Contract |
| --- | --- |
| DocumentId / CollectionId | Persistent logical identity independent of path, title and parent. Persist an import map for legacy files without IDs. Matching titles alone cannot establish identity across imports |
| RevisionId | Immutable revision of tree, reading order, relations and required resources. Recompression, relocation and reindexing preserve it. Reject conflicting roots under the same identity and revision |
| NodeId / ContentRef | Add persistent node keys. References carry document, revision, node and optional half-open UTF-8 byte range on grapheme boundaries. Refer to atomic equations and figures whole. Map existing snapshot-local NodeId offsets separately |
| ObjectId / ChunkId | The former identifies type, schema version and canonical uncompressed payload. The latter identifies a stored representation. Use an established SHA-256 library over typed, length-delimited object bytes. Until canonical encoding is specified, deduplicate byte-identical objects only |
| OccurrenceId | One placement in a logical view. A passage can occur twice and each occurrence can span regions. Source annotations follow ContentRef. Local annotations additionally bind to a view and occurrence |

Moves retain keys. Splits and joins record old-to-new range mappings. Resolve across revisions by explicit mappings first, then offer candidates using surrounding text. Mark deleted or ambiguous targets unresolved instead of silently rebinding. Mark relations as authored, compiler-derived, imported or inferred and distinguish required dependencies from ordinary links.

### 3.2 From source to a readable snapshot

Retain the [IR](IR.md) and [cascade](CASCADE.md). Expand packages, resolve labels and resources, map source ranges and retain matched styles plus conditions that depend on target size. Upstream results may include provenance. Mark it unknown for bare numbers. Compilation errors point to source ranges. Layout errors add the target, region and unsatisfied rule.

Visual and textual frontends both supply templates, anchors and constraints. Dragging a frame edits its template geometry without baking line breaks into prose. Preview reuses the in-memory snapshot. The reader interprets compiled data only.

### 3.3 Document structure and reference resolution (in-memory C++)

[DocumentSnapshot](../include/typiset/structure.hpp) indexes a validated document in two ways. Author order supports reading and section expansion. Node keys locate content. The importer supplies one nonempty key per block, unique within the revision. Preserve keys when moving paragraphs and publish a new revision for content changes. Legacy XML offsets, titles, paths and page numbers cannot serve as durable keys. Legacy files require an external key mapping. Section 8.2 persists the mapping in the prototype.

| Structure | Resolution rule |
|---|---|
| Document root | Material before the first heading belongs to the root. A document without headings retains every block |
| Section | The heading is the node. Its extent includes the heading and stops before the next heading of equal or higher rank. Skipped levels attach to the nearest enclosing heading and retain their actual rank |
| Block | Body text belongs to the current heading. Block selection includes only the node. Subtree selection includes the node and all descendants |
| Reference | `ContentRef` pins a document, revision and node key. Any missing target fails the entire request without falling back to the latest revision |
| Occurrence | `ResolvedView::reference` maps a view occurrence to its origin. Repeated passages share their source and retain separate reading positions |

For example, select the installation subtree from manual M revision 1, an explanation from textbook T revision 3, then the installation heading alone from M revision 2. The selection list determines order. The first item includes the old steps and the last displays only the new heading. Identical heading text still resolves to distinct revisions.

`DocumentCatalog` registers each document and revision pair once and rejects duplicate registration. Only referenced snapshots enter the view, in first-use order. They survive catalog destruction. Expansion retains the limits of 100,000 blocks and 8 MiB of text. References currently address whole blocks and recomposition still requires the simple ASCII layout path. Sections derive from existing blocks. See sections 3.4 and 8.2 for semantic indexing and storage. Revision migration remains future work.

### 3.4 Semantic tree and content graph (in-memory C++)

`DocumentCatalog::snapshot` checks a reference and returns a shared snapshot. Traverse containment via `root_nodes()` and `semantics()`. Block nodes keep their snapshot block indices and distinguish sections, paragraphs, code, author metadata, abstracts, keywords, notes and bibliography entries. A table header owns its consecutive rows. Formulas and rasters belong to their blocks. Fonts appear at the root as document resources. Asset slots locate original data within the parent block or document font table. Assets lack persistent keys and cannot be selected as blocks.

`relations()` builds a separate graph from validated links. Each node lists edge indices in `outgoing` and `incoming`. An edge identifies the original byte range through its source block and link index. The target role distinguishes ordinary links, notes and citations. External links preserve their address without a local destination. Repeated references to one note produce separate edges. Cycles leave tree traversal unchanged. Links resolve within one revision. Cross-document composition still uses explicit selections.

## 4. View engine and transclusion

A view plan selects original ranges, expands required context, groups and orders references into a logical view. The default preserves author order and numbering. A comparison must accompany results with precision, units and timing scope or mark comparability unknown. Frozen views pin resolved selections. Live views rerun plans and report differences. Optional models suggest editable plans and relations. Explicit queries run without a model.

For an instruction manual, textbook and benchmark report, build a view in the following steps. Keep selection reasons inspectable and allow a return to the original sequence.

| Stage | Result and invariant |
| --- | --- |
| ViewPlan | Pin scope, revision policy, filters, groups and prerequisites. Retain coverage gaps from partial queries |
| Transclusion | Embed instructions, exercises and charts by reference. Keep captions, units and applicable models. Explanatory notes may collapse |
| LogicalView | Order by prerequisites with source order as a stable tie-break. Report nodes in conflicting required orders. Qualify duplicate author numbers by source |
| Reading mode | Original, study and comparison views share content objects. Each gets its own occurrences and rules while sources remain unchanged |

A comparison view pairs metrics. A graph view connects nodes. Both preserve a linear traversal for accessibility. Narrow layouts may stack pairs or present adjacency lists. If a target cannot preserve mandatory relationships, report the missing capability and request an alternative.

### Explicit plans and pinned results

[ViewPlan](../include/typiset/view_plan.hpp) runs against an in-memory catalog. The example assumes two registered reports with importer-supplied node keys.

```cpp
using namespace typiset;
ViewPlan plan;
for (std::string id : {"A", "B"}) {
    PlanItem metric{id, {{id, "", "elapsed"}}, "elapsed"};
    for (std::string key : {"precision", "unit", "timing-scope"})
        metric.required.push_back({key, {id, "", key}});
    plan.items.push_back(metric);
}
auto pinned = plan.execute(catalog, {{"A", "v1"}, {"B", "v1"}});
auto updated = plan.execute(catalog, {{"A", "v2"}, {"B", "v1"}});
auto changed = updated.changes_since(pinned);
QueryView reading(updated);
auto scroll = continuous(reading, ReadingMode::compare, {800});
auto pages = paginate(reading, ReadingMode::evidence, {320, 600});
```

1. Each unique item ID selects a block or subtree. `contains` filters the root by case-sensitive substring. Explicit revisions stay pinned. Empty revisions use caller-supplied bindings. Missing bindings, revisions and nodes appear in `gaps()` without positional fallback.
2. Ancestors supply headings and table headers by default. Declare domain context such as precision, units and timing scope explicitly, including across documents. Missing requirements mark the item and its dependents `Unconfirmed`. Inspect gaps before rendering since absent selections have no lines. Confirmation covers declared dependencies only. It does not validate unit compatibility.
3. Topological ordering uses first appearance of each revision, original block position and plan order to break ties. Errors identify an actual cycle. Context precedes each selection. Results share immutable snapshots and allow up to 100,000 expanded blocks and 8 MiB of text. Use `reference(i)` for provenance and `resolve()` for a plain-text ResolvedView.
4. `QueryView` aligns roots with matching nonempty groups. Repeated entries from a source occupy separate rows. Comparison rejects pairings that violate context or prerequisite order. Topic and evidence remain available. Each line's passage index addresses the planned occurrence.
5. Retain a result to pin it. Re-execute with updated bindings and call `changes_since` for IDs added, removed or changed in position, reference, context, grouping or gaps. Use pin for revision bindings and publish for independent books. Update explicitly. Source numbering in text survives. The plan does not infer numbering or semantic relationships.

### 4.1 Query-driven reading in C++

[QueryView](../include/typiset/reading.hpp) consumes positional hits from one book or a merged library. It fetches matched blocks and fonts for participating revisions, verifies the source bytes and groups repeated hits within each block. The view retains its data after the reader closes. Calling `rows` changes the grouping without repeating search.

| Mode | Organization |
|---|---|
| Topic | One copy of each matching block in source order, grouped under document and revision labels |
| Compare | Pair identical explicit anchors. Pair remaining unanchored blocks by their ordinal among unanchored matches. Each group states its basis. A missing counterpart leaves a gap on wide surfaces. Ordinals imply no semantic equivalence |
| Evidence | Keep the entire matching block with the document, revision, node, all half-open UTF-8 byte ranges and outgoing link targets |

`continuous` and `paginate` reuse the typesetter’s wrapping, embedded fonts and inline formulas. Wide comparisons synchronize line bands across sources. Narrow layouts stack the same groups. Each line maps to a row and passage through `origins`. The returned passage retains the original block. Reading layouts use captions and table row text, omit images and source styling, and leave linked material at its source. Continuous layout currently materializes every line before viewport filtering. Views reject more than 100,000 hits, 8 MiB of selected text or 128 MiB of accounted assets.

Call `capture` on a body line in `origins` to record a revision (`TraceDepth::revision`), block (`block`) or line start (default `line`, a UTF-8 byte offset within the block). Generated labels return no position. The caller keeps the resulting `ReadingPosition` and calls `restore` on a new layout after changing width or mode. Revision and block positions select the first matching body line in display order. Line positions select the line containing the saved offset. Page and line indexes start at zero, continuous flow uses page zero, and `top` gives the band top. Missing targets and revision mismatches return no location.

## 5. Free placement and automatic flow

A layout request separates the placement algorithm from space boundaries. Flow and grid can extend continuously or fragment across discrete pages. Readers pan and zoom over a spatial layout. Page count, page numbers and spreads belong only to a paginated result. Continuous and spatial results expose bounds and visible fragments without inventing page numbers.

A flow region provider supplies space on demand. Columns, pages and threaded frames share one continuation protocol. Continuous mode extends as needed. Graph placement uses a separate algorithm with the same fragment map and drawing records.

Page templates and hand-placed frames both produce regions. Threaded frames share a flow cursor. Parallel translations advance independently to synchronization points. Preserve whole-paragraph measurement at constant width. Resume shaping, paragraph and table state at legal breaks when widths change. Query free intervals across the full line height. Floats initially affect following content only. Bound backtracking and report overflow. Each step must consume content, move through a bounded set of new regions or stop with a diagnostic.

```mermaid
flowchart TB
  T["Opening template · free frames"] --> A
  U["Paged or continuous region provider"] --> C
  M["Main flow"] --> A["Wide frame A"]
  A -->|Continuation cursor| B["Narrow frame B"]
  B --> C["Next page or continuous region C"]
  N["Note flow"] --> D["Note frame D"]
  B -.->|Paragraph anchor| D
  X["Figure contour"] -->|Exclude intervals| B
```

At the A–B transition the cursor preserves block, inline break, first-line state, table continuation and pending notes. B queries available intervals over each line band after excluding the figure and its margins. Recheck intervals when math increases the line height. D follows an anchor without consuming main text. Parallel translations need two cursors and synchronization points rather than continuation into the other language.

Enforce hard constraints first. Keep a heading with its opening lines, captions with figures and designated explanations behind their figures. Among feasible candidates compare line quality, figure distance and column balance. Keep whole-paragraph optimization at fixed width and recompute affected ranges for variable widths. Break ties by stable template priority.

### 5.1 Implemented region flow

[The C++ flow API](../include/typiset/flow.hpp) treats one, two or many columns as templates for ordered regions. A region is a rectangle in points with optional exclusion rectangles in the same coordinates. `flow::columns` generates equal measures and leaves rounding residue at the trailing edge. Callers may change individual rectangles or supply a completely different sequence. Sequence order controls reading order independently of coordinates. The same geometry supports successive parts of one story or separate flows synchronized by a comparison layout.

`RegionCursor::probe` inspects the full proposed line height without consuming space. `take` commits the widest available interval, breaking ties to the left. Overlapping exclusions form a union. When no interval fits, the next candidate starts at the nearest intersecting lower edge. The first line drops leading paragraph space. All ranges are half-open.

`TextFlow::fill` resumes from the occurrence and UTF-8 byte position, keeping shaped clusters across frames. A copied flow is a checkpoint. An empty frame can be followed by a larger one. `flow::paginate` repeats a frame sequence and rejects a complete page that makes no progress. The [example](../examples/flow/regions.cpp) combines a full-width opening, two columns and an inset with a separate exclusion rectangle.

Variable-width frames accept simple text and headings, including embedded fonts in an original view. Ordered cross-source selection retains its ASCII restriction.

### 5.2 Multiple flows, anchors and contours

`flow::compose` schedules independent stories in anchor dependency order. Each story supplies a view, type size and ordered regions. Templates allocate nonoverlapping regions between stories.

Floats are ordered by occurrence. After the anchor’s first line the engine tries the requested left or right edge, including padding. A float that cannot fit moves with subsequent text to the next region. A placed float excludes space from following lines in that region. A whole page without progress reports overflow. Each entry in `Composition::fragments` corresponds to a page drawing record and identifies its story, frame, occurrence, source block, byte range and vertical extent. Image entries also identify their float.

Simple polygons can clip the available area or exclude obstacles. Ellipses and byte masks generate exclusion contours. Conservative one-point strips are combined over the full line height. The engine uses the widest interval and does not split a line across multiple gaps.

### 5.3 Rich content across variable-width frames

`flow::paginate` and `flow::MeasuredFlow` use a whole-view `LayoutObject` for rich content. The template orders regions of independent widths, heights and positions. Titles and authors flow with the body. The template controls geometry without automatic running heads, page numbers or column balancing.

Start with `split(0, region)`. Its `end` is an opaque checkpoint local to this flow. Probing preserves the previous checkpoint. `no_fit` retries elsewhere, `next_region` follows template order, `next_page` skips the remaining frames and `complete` ends the flow. A full page without progress reports overflow. Pagination finalizes return links after placement.

The engine caches measurements by object and width and uses the tallest frame for fresh-frame constraints. A paragraph can resume at its source byte, adjusting spans, links, inline formulas and footnote calls. A simple nonfloating pipe table resumes by data row and repeats its header at the new width. Figures are sized for the selected width. Inside a composite object or a split footnote without a portable breakpoint, continuation waits for the original width.

A width rejection applies to one group. Earlier content can occupy the frame up to a legal break.

### 5.4 Object layout protocol (C++)

[flow.hpp](../include/typiset/flow.hpp) exposes four contracts. A `LayoutObject` owns a snapshot of the original view and can represent the whole flow or a single source block. Select a table by its head to include its rows. `Constraints` supplies an absolute rectangle and a keep policy. `BreakToken` identifies a checkpoint in that object, including source block, byte and internal row where applicable. `LayoutFragment` records the starting token, the result with its next token, reserved bounds and drawing lines.

```mermaid
flowchart LR
  V[LogicalView] --> O[LayoutObject]
  C[Constraints] --> F[Fit]
  T[BreakToken] --> F
  O --> F
  F --> M[Measurement]
  M -->|layout| L[LayoutFragment]
  M -->|next| T
```

`measure` and `layout` share fitting and placement arithmetic. Only the latter emits drawing lines. A token can be retried at a new position or width and survives moving its object. A token from another object is rejected. A failed fit consumes nothing. The reported height includes space reserved through the bottom of the frame for notes and bottom floats.

### 5.5 Object tree, caching and region providers

`LayoutObject::tree()` describes the original source in half-open block ranges. The root contains independently measured groups. Tables, aligned equations, panel groups and explicit keep chains can span multiple source blocks. Compound groups expose those blocks as leaves. Footnote definitions are assigned to the first citing group.

Tree construction scans structure and links. Fitting starts at the group containing the token, measures successive groups on demand and includes overflow material for legal break selection. A new width can remeasure a paragraph suffix without measuring the whole article. Each group retains up to four widths, including rejected measurements. One separate entry holds the latest resumed suffix. `stats()` reports measurements, cache hits and geometry rejections. Each revision owns an immutable view and its break tokens.

`RegionProvider` supplies a maximum fresh height and a callback receiving the zero-based page number and next source position. It returns an ordered sequence of frames for that page. Fixed templates repeat the same sequence. Single-story text and rich content share scheduling and progress checks. Multi-story anchors and query views retain their own adapters. `MeasuredFlow::split` remains available for numeric checkpoints.

### 5.6 Nested containers and rich content around obstacles

A `Container` wraps an ordered, half-open block range. Its left and right insets accumulate down the tree and apply to every continuation, repeated table header, figure and note. Siblings must be disjoint and ordered. The constructor rejects ranges that split a measurement group, empty containers and nesting beyond 64 levels. In the following example the source has at least five independent blocks. Blocks 2 and 3 have a combined left inset of 30 points.

```cpp
using namespace typiset::flow;
const Container sections[] = {{1, 5, 12, 8, {{2, 4, 18, 16}}}};
LayoutObject root(view, {420, 560}, {}, 12, 500, sections);
Region area{{24, 30, 372, 500}, {}};
area.exclude_ellipse({24, 90, 120, 140});
auto fragment = root.layout({area.bounds, true, area.exclusions});
auto resume = fragment.result.next;
```

`BreakToken::path()` records child indices from the root to the active measurement group. The group restores the source byte or internal row. The next sibling uses its own inherited insets. Tokens are local to one immutable layout object. Containers do not introduce an additional document or font namespace.

`Constraints::exclusions` borrows absolute rectangles for one call. Polygon clipping, ellipses and masks feed the same geometry. Rich layout coalesces dense edges into vertical bands and uses one widest free interval across each band's full height. A tall object can retry across several bands. Forced frame and page breaks end the current frame. `LayoutFragment::bands` maps each occupied rectangle to a half-open drawing-line range. This conservative policy may leave space unused. It does not split a line between both sides of an obstacle or split a table cell internally.

### 5.7 Story coordination and synchronization

An `Anchor` identifies a story and a zero-based occurrence. Its lower bound is the first line top or last line bottom plus a nonnegative offset. Forward references work. Cycles and missing anchors fail. Rich stories use native figure blocks. The separate `Story::floats` list applies to simple text. Line origins distinguish auxiliary material such as footnotes from anchor targets. Local link identifiers are scoped by story.

An ordered sequence of `SyncPoint` values aligns the actual page and top of participating occurrences. Each story advances strictly between its synchronization points. Rich content can pause at group boundaries. If one member spills, the solver raises the others’ lower bounds and retries with cached measurements. Repeated incompatible placements or a conflict with an earlier alignment fail. This solver assumes repeating region templates.

### 5.8 Incremental layout across revisions

Call `reflow(provider)` on a whole-view `LayoutObject`, then `revise(view)` and `reflow(provider)` after an edit. Old tokens expire. Matching groups at the same indices can transfer width measurements when structure, content, style and referenced notes agree. Global font or resolved profile changes invalidate the cache.

Frame reuse requires matching input cursor, frame ordinal, bounds and exclusions. Dependencies include lookahead used to choose a break. Reuse resumes when the cursor and geometry converge. `stats()` reports transferred groups and reused and computed frames. Retaining drawing commands costs memory. Use `paginate` to avoid recording frame plans. The cache covers one layout object. Separate `compose` calls rebuild story coordination.

## 6. Reader runtime, rendering and incremental updates

Fragments connect occurrence, source range, region and bounds. Continuous mode may chunk internally without forcing page turns. Preserve reading anchor and viewport offset across font, screen and pagination changes. A reader may pin a figure beside its explanation or return it inline on narrow screens. Keep evidence selection stable until the reader changes views. PDF and screen share drawing records. Selection, annotations and hit testing consult the fragment map.

```mermaid
sequenceDiagram
    participant R as Reader
    participant V as View engine
    participant E as Layout engine
    participant B as Output backend
    participant F as Fragment map
    alt Paint settings only
        R->>B: Replay current display list
    else View or geometry changed
        R->>F: Capture text range, occurrence and viewport offset
        alt Reading task changed
            R->>V: Update view plan
            V-->>R: New logical view and source gaps
        else Only size or preferences changed
            R->>R: Reuse current logical view
        end
        R->>E: Submit view, target and request generation
        E-->>R: Return matching display list and fragment map
        R->>F: Resolve reading anchor in new map
        F-->>R: Coordinates or explicit miss
        R->>B: Present latest valid display list
    end
```

The reader owns scrolling, disclosure, selection, annotations and keyboard focus. Swap the display list and fragment map together only for the latest request. If a new view filters out the anchor, explain the change and retain a return path. Accessibility and copy operations traverse logical order independently of paint order.

Invalidate by stage. Content or relation edits reselect affected live views. Font, style, width or layout-rule changes invalidate relevant measurements. Reuse later pagination plans only when cursor state, geometry, remaining input, notes and pending floats agree. Repacking alone invalidates physical addresses. Bind drawing snapshots to engine, fonts, template and target versions.

Key layout caches by view revision, policy, region bounds, font metrics and geometry-affecting capabilities. Repaint for color changes or switching between matching proof and print targets. Recompose the same view when printable width, font metrics or static alternatives change. Print hover definitions as notes so required information survives without interaction.

## 7. Lessons from four storage systems

### 7.1 ZIM / libzim

[Cluster](https://github.com/openzim/libzim/blob/main/src/cluster.cpp) locates blobs through an offset table. [FileImpl](https://github.com/openzim/libzim/blob/main/src/fileimpl.cpp) locates and caches clusters. The [Xapian writer](https://github.com/openzim/libzim/blob/main/src/writer/xapianHandler.cpp) adds search data as separate archive content. Grouping small items improves compression opportunities but a paragraph read can expand neighbors. Separate objects from compression units and group by access locality. Cross-archive search also needs explicit coverage metadata. Concatenating search databases cannot supply it.

### 7.2 SQLite / FTS5

[SQLite's file format](https://www.sqlite.org/fileformat.html) organizes B-trees and overflow data in fixed pages. [FTS5](https://www.sqlite.org/fts5.html#fts5_data_structures) organizes terms and document lists into immutable segment trees with tiered merging. The [implementation](https://github.com/sqlite/sqlite/blob/master/ext/fts5/fts5_index.c) indexes long lists for skipping. It suits writable local catalogs, annotations and a search prototype. Database page numbers, rowids and internal segments are local implementation details, unsuitable for durable publication identity or segment interchange.

Committed data may remain in the [WAL](https://www.sqlite.org/wal.html). For a distributable SQLite prototype, use the [backup API](https://www.sqlite.org/backup.html) for a consistent snapshot, close the destination and verify independent reopening. Benchmark SQLite + FTS5 both as federated databases and as a single imported database before committing to a custom index format.

### 7.3 Lucene

[SegmentInfos](https://github.com/apache/lucene/blob/main/lucene/core/src/java/org/apache/lucene/index/SegmentInfos.java) selects visible segments through commit metadata. [IndexWriter](https://github.com/apache/lucene/blob/main/lucene/core/src/java/org/apache/lucene/index/IndexWriter.java) can copy compatible segments on directory import or merge through readers. [Document numbers](https://lucene.apache.org/core/10_3_1/core/org/apache/lucene/index/IndexReader.html) can change on rewrite. Adopt immutable segments, snapshot visibility and background consolidation. Keep compact numbers local and return durable source references. Route around irrelevant segments and measure worst cases for common terms.

### 7.4 Git

[Pack and index formats](https://git-scm.com/docs/gitformat-pack) separate stored representations from fanout and offset lookup by object name. The [multi-pack index](https://github.com/git/git/blob/master/Documentation/technical/multi-pack-index.adoc) and [reader](https://github.com/git/git/blob/master/midx.c) resolve names to packs and locations without scanning every pack. Adopt immutable objects and a shared directory. Keyword queries still require postings. Omit cross-chunk delta chains initially to bound random access and extraction dependencies.

**Prototype read-only publication snapshots first.** Extend independent TYPS frames with a paged directory and relocatable index segments. SQLite is an option for writable workspaces. Defer the wire format decision until §12. These four systems inform the design without requiring their runtimes in the reader.

## 8. Single-file publications and libraries

Collection manifests contain ordered references to document and child collection revisions. Multiple parents may share a sublibrary. A book can present a collection with a cover, chapter order, default view and print snapshot. Membership must form a DAG. Ordinary references may cycle. Bound expansion with a visited set, depth and object budgets. The publication root can be a document or collection. Reads never recurse through nested archives.

```text
Header -> generation root -> manifest + directory roots + index catalog
ObjectId -> directory page -> (ChunkId, decoded offset, length)
ChunkId -> (file offset, stored size, decoded size, codec, dictionary, checksum)
```

Page directories by key range, retain roots and load leaves on demand. Use 64-bit file offsets and sizes. Only physical directories hold absolute container addresses. Index segments, views and content use logical IDs or segment-relative offsets. Declare required and optional features, roots, versions, dictionaries, index coverage and publication snapshots. Opening reads the header, commit root and needed directory pages without materializing the library.

**Self-containment test.** Every required path from the root resolves locally, including content, fonts, images, styles, templates, embedded passages and decoding dictionaries. Frozen views include selections and required context. Mark partial source availability. A promise of full source navigation requires the full source. External links may be offline. Fail publication with a dependency path if required resources are missing or redistribution is disallowed. Never evict designated publication snapshots as cache.

### 8.1 Operations

| Operation | Read and write scope | Result |
| --- | --- | --- |
| Mount | Pin multiple snapshots and federate directories and queries without copying bodies | Temporary library dependent on inputs, never labeled self-contained |
| Pack / Merge | Create a root, traverse manifests and directories, copy required compatible frames and segments, rebuild locations and coverage | Independently distributable and mergeable file |
| Extract | Compute required closure from selected roots. Repack mixed chunks and trim indexes | Book, sublibrary or frozen view without unrelated text, terms or private annotations |
| Compact | Rewrite reachable objects into a new file, regroup, deduplicate, consolidate indexes and verify before replacement | Preserve logical roots and references. Specify retained history explicitly |

Preserve shelf edges in input order. Cover each distinct document revision once in search. Retain different revisions and default to explicitly selected active revisions. If inputs disagree on the active revision, retain both and require a choice or an explicit all-revisions query. Separate IDs survive matching titles. Shared storage preserves distinct source attribution.

Copy whole chunks only when all objects may ship, codecs and dictionaries are compatible and internal references relocate. v15 checks include entry metadata and require adjustment on relocation. Rewrite partially selected chunks and mixed search segments. Full merges process directory metadata and at least the unshared compressed bytes. Only mounting avoids that copying.

### 8.2 Implemented storage and search

[PublicationReader](../include/typiset/publication.hpp) opens single v17 books and `TYPSNAP2`, `TYPSNAP3`, `TYPSNAP4` and `TYPSNAP5` libraries. New large libraries [page the bitmap by six-byte gram hash bucket](BOOK.md) for on-demand reads. A v17 book also retains its compiler tree and indexed pages. Merging copies the reading objects and search segments only. Keep the original book for compiler-tree access or precomputed page export. The earlier `TYPSNAP1` prototype supports reading and key lookup only.

- Each revision maps stable keys to local blocks. A block lookup fetches the key table, object manifest, requested block and its attachments. Fonts, blocks, equations and raster data have independently compressed frames up to 256 KiB each. Byte-identical compressed objects can share storage. Full loading validates the reassembled document and rebuilds semantic relationships.
- Shelves are stored children first. The last shelf is the root. Merge adds a parent over the input roots and preserves their order. Multiple memberships point to one revision entry. Conflicting source representations of the same revision fail closed, including different compressed encodings. The current limits include 16384 revisions, 65536 shelves, an 8 MiB root and one million physical frames. Writers assemble output in memory.
- Merge reads input directories and checks compressed frame bounds, checksums and Zstd framing. It relocates local frame references and remaps six-byte gram bitmaps without parsing text or rebuilding positional postings. Payload validation happens on access. A missing or damaged required segment raises an error when accessed.
- Each revision has a 256-byte trigram filter. Long Chinese revisions can store complete postings for selected frequent Han singles and pairs. Other queries filter groups of blocks and verify candidate text directly. Older positional segments remain searchable. Common queries may touch every segment. Results include overlapping matches in revision and source order, with half-open byte ranges. The CLI streams all hits. The C++ convenience method `search` defaults to 1000 hits and `visit_hits` streams them.

See the [book guide](BOOK.md) for commands and migration.

## 9. Library search and fast merging

The object directory resolves IDs. Structural indexes find nodes by heading, type and range. Forward and reverse edges support provenance and context expansion. Full-text segments serve term hits. Layout indexes retrieve display records by target and page. Vector indexes are optional derivatives. Do not compare vectors across different models, dimensions or metrics. Missing search indexes must never block reading.

**Segment contract.** Store format version, fields, analyzer fingerprint, coverage, local ID map, dictionary, blocked postings, optional positions and statistics. Fingerprint language, Unicode normalization, case handling, Chinese segmentation dictionary and versions. Index paragraphs or independent objects as records. Map local ordinals to ContentRef and normalized tokens to source ranges for highlighting. Reset positions per field. Phrases stay within a paragraph by default. Sort postings by ordinal, encode gaps as variable-length integers and add skips for long lists.

### 9.1 First query after merge

1. Enumerate expected record ranges per revision, field and analyzer. Choose one authoritative segment per range and mask overlaps. Deleted or old records remain visible only in snapshots retaining them. Register identical segments once.
2. Attach compatible segments directly. Catalog term ranges and optional filters with no false negatives. Analyze queries per configuration, filter live records in candidate segments and merge by source. Truncating local results to K before duplicate filtering can hide valid hits.
3. Initially return deterministic source order with matched ranges, revisions and coverage. For BM25 use live record counts, document frequencies and mean field lengths across compatible segments. Recount affected postings under masks. Avoid summing overlapping statistics or mixing scores from different analyzers.
4. Report complete, partial or unavailable per field with missing ranges and reasons. Missing segments, absent positions, unsupported analyzers or integrity failures preclude a complete result for affected queries. Strict requests fail and permissive requests return known hits. Rebuild only affected coverage. Default physical merges require complete agreed full-text fields before publication. Partial coverage is opt-in.

In the example A covers M and R, B covers M and T. Mask M in B while keeping both shelf entries. If T lacks a Chinese index, report 2/3 document coverage and rebuild T. Compatible segments work before background consolidation. A frequent term may touch every segment. Trigger consolidation from observed segment probes, tail latency, stale fraction and rewrite bytes.

## 10. Compression, sharing and read budgets

Deduplicate byte-identical immutable objects before grouping by purpose and access locality. Start with stored bytes and independent Zstd frames against v15 level 3. Vary chunk size experimentally. Bound groups by decoded bytes, split oversized resources into extents and record total length. Prefer document and permission boundaries to reduce extraction rewrites.

| Data | Representation and read cost |
| --- | --- |
| Manifest, directory, routing | Read small roots directly and address leaves independently. A lookup must not expand the entire directory |
| Text, tree, styles | Use local string pools, shared styles and adjacent paragraphs. Resolve subranges and measure decoded bytes per paragraph |
| Images, fonts, math | Retain encoded media and store raw when compression gives no gain. Share only identical redistributable font payloads. Subsetting is a publication decision. Retain math source and required fonts |
| Postings and drawing records | Align postings blocks to skips. Fetch indexed pages independently with shared immutable fonts and images. Report layout bytes separately from body bytes |

The [Zstd frame specification](https://github.com/facebook/zstd/blob/dev/doc/zstd_compression_format.md) permits omission of the dictionary ID. Bind each trained dictionary explicitly by immutable object reference, store it raw and forbid dictionary chains. Validate it before decoding and check decoded length. Merges preserve distinct dictionaries and extraction carries dependencies. Never ship a dictionary trained on private material with a public excerpt. Recompress without it when necessary. Count dictionary bytes, cold load and cache residency.

## 11. Publication, failures and compatibility

**Write a new file first.** A single writer streams a temporary file on the destination filesystem, externally sorts large directories and finishes the manifest, directory roots and integrity records. Flush, independently reopen and validate, then publish via supported atomic replacement and persist directory changes as required by the platform. Preserve the old file on replacement failure. Where atomic replacement is unavailable, publish a distinct file. Caches and scratch files are outside the deliverable.

**Consider append later.** Append new chunks and changed directory paths only. Persist data before publishing an alternate commit slot with generation, length, root pointer and integrity check. Select the highest valid generation and ignore uncommitted tails. Stop if neither root is valid. Inject truncation and power loss at write boundaries and require either the previous state or the complete new one. Wait for old readers or preserve their immutable file handles during replacement and compaction. Gate append on these tests.

**Untrusted input.** Validate versions, types, offset and length arithmetic, bounds, directory ordering, overlaps, frame lengths and dictionary dependencies before use. Bound entries, decoder windows, per-block and cumulative expansion, concurrent buffers, nesting, query and layout steps. Preserve v15 limits. Derive new limits from fixtures and memory measurements. File declarations cannot raise local budgets. Reject damaged roots and isolate local failures to affected objects and coverage. Fast checks cover structure and stored-byte integrity. Deep checks decode and recompute object IDs. Checks alone cannot authenticate a publisher.

**Version policy.** Retain the [v1–v14 and v16 document path](../src/format.cpp) and v15 book reader. Leave v16 allocated. A first adapter can expose a legacy file as a bounded read-only extent with original bytes and page indexes, converting to objects on demand. Advertise only recoverable structure for files lacking source trees. Measure first import and text indexing separately from merge. Page indexes cannot answer full-text queries. Reject operations requiring unknown mandatory features. Skip optional derived indexes with explicit gaps. Report lost relations, views and revision support on legacy export.

## 12. Delivery sequence and decision gates

1. **Baseline and adapters.** Preserve compile, export and reader-only builds. Extend [book tests](../tests/book.cpp), [page edges](../tests/page_edges.py) and [retained fonts](../tests/retained_fonts.py). Compare text, pixels, links and order per page in the original view. Reopen after removing authoring files.
2. **Identity and read-only composition.** Run the opening A/B case plus repeated merges, alternative nesting, name collisions, conflicting revisions, missing dictionaries and cycles. Nesting may alter shelf order but must preserve the same scoped source set. Check extracted files for unrelated data.
3. **Index and storage comparison.** Compare SQLite + FTS5 and portable segments on identical inputs, analyzers and queries. Check Chinese and English terms, phrases, filters, duplicate revisions, deletions, source ranges and ranks against a full rebuild. Compatible merges must parse zero bodies, retokenize zero records and recompose zero pages. Account for deep verification separately.
4. **Cross-document views and layout.** Start with explicit references and the five inputs in the [reading experiment](DIRECTION.md). Test unequal frames, parallel flows, anchor restoration and invalidation of live views. Compare incremental output with fresh layout. Evaluate optional semantic suggestions last.

**Independence checks.** Hold a comparison view fixed across continuous columns and paginated grids. Check occurrence IDs, pairings, qualifications and source ranges. Preview and export one paginated result to PDF. Require matching page breaks, line breaks and glyph positions without reselection or recomposition. On the same device and policy, switch from original order to a topic view and verify that the source and original snapshot remain unchanged.

### 12.1 Benchmarks and format freeze

Extend [book_benchmark.py](../tests/book_benchmark.py) and BookIO. Pin inputs, queries, seed, hardware, build options and analyzers. Separate cold and warm caches, first hit and complete results, logical requests and physical I/O. Report initial import, mount, merge, missing segment rebuild, extraction and compaction separately.

| Variable | Measurements and decision |
| --- | --- |
| Long Chinese books, math papers, image collections, short documents and versioned manuals | Break down body, font, media, index, dictionary and snapshot bytes. Isolate deduplication from compression gains |
| 16, 64, 256 KiB and 1, 4 MiB chunks, stored bytes, fast and dense Zstd settings, with and without trained dictionaries | On held-out data measure build throughput, random passage and page P50/P95, expanded-to-useful byte ratio and peak memory. Brotli, LZ4 and Deflate are optional comparators |
| Grow unrelated books and segment counts around a fixed target. Include rare, frequent and absent terms | Record directory pages read at open, segments probed, query P95, merge I/O, scratch space and reuse ratio. Reject designs that scan the entire library on open or page access |

Prefer fewer custom formats if the SQLite baseline meets independent distribution, compatible index reuse and access budgets. Require measured need before freezing custom directories or segments in the [format specification](FORMAT.md), including byte layout, feature bits, integrity fields, canonical encoding and budgets. Supply minimal binary fixtures, malformed samples and cross-platform measurements. No new-format performance results are claimed.
