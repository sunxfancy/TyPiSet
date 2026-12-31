# ACM 与 IEEE 原文对照稿

这两份稿件用来检查 TyPiSet 的会议论文语言能否承接真实投稿源，而不是用手写短例。

| 稿件 | 原文 | 原文版式 | TyPiSet 样式 |
| --- | --- | --- | --- |
| [acm-agentstop](acm-agentstop/paper.md) | Pham 等，*AgentStop*，arXiv:2605.15206，ACM CAIS '26 | `acmart` `sigconf`，Letter，20 页 | [acm.scss](acm-agentstop/acm.scss) |
| [ieee-vis30k](ieee-vis30k/paper.md) | Chen 等，*VIS30K*，arXiv:2101.01036，IEEE TVCG | `IEEEtran` `journal,compsoc`，Letter，12 页 | [ieee.scss](ieee-vis30k/ieee.scss) |

两篇原文都在 arXiv 以 CC BY 4.0 发布。转换稿保留作者、正文、图表和参考文献，并在各目录的说明里写明出处。VIS30K 中若干示例图在原文里标注为 IEEE 版权、经许可使用；这里只作为该文图表的转换副本。

对照用的 PDF 图放在各篇的 `figures/` 目录。原文 LaTeX 没有放进仓库。需要重编对照 PDF 时，从 arXiv 取源：

```sh
curl -L -o agentstop.tgz https://arxiv.org/e-print/2605.15206
curl -L -o vis30k.tgz https://arxiv.org/e-print/2101.01036
```

TyPiSet 可直接读取 PNG、JPEG 和 PDF 图。每张解码图最多 8 MiB RGB，一篇文稿的图合计最多 192 MiB。PDF 图按裁切框栅格化后进入同一预算。差异记录在 [LAYOUT_DIFF.md](LAYOUT_DIFF.md)，逐项得分在 [TRACKING.md](TRACKING.md)。

在仓库根目录、已编译的 `typiset` 下：

```sh
typiset build papers/acm-agentstop/paper.md /tmp/acm.typs \
  --style papers/acm-agentstop/acm.scss --bib papers/acm-agentstop/references.bib \
  --font /usr/share/fonts/truetype/noto/NotoSerif-Regular.ttf \
  --font /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf \
  --font-bold /usr/share/fonts/truetype/noto/NotoSerif-Bold.ttf \
  --font-italic /usr/share/fonts/truetype/noto/NotoSerif-Italic.ttf \
  --font-bold-italic /usr/share/fonts/truetype/noto/NotoSerif-BoldItalic.ttf
typiset export /tmp/acm.typs /tmp/acm.pdf --target 612x792 --format pdf

typiset build papers/ieee-vis30k/paper.md /tmp/ieee.typs \
  --style papers/ieee-vis30k/ieee.scss --bib papers/ieee-vis30k/references.bib \
  --font /usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf \
  --font /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf \
  --font-bold /usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf \
  --font-italic /usr/share/fonts/truetype/liberation/LiberationSerif-Italic.ttf \
  --font-bold-italic /usr/share/fonts/truetype/liberation/LiberationSerif-BoldItalic.ttf
typiset export /tmp/ieee.typs /tmp/ieee.pdf --target 612x792 --format pdf
```

本次对照结果：ACM 原文 20 页，TyPiSet 为 25 页；IEEE 原文 12 页，TyPiSet 为 12 页。逐项得分见 [TRACKING.md](TRACKING.md)。

## 其他论文的印刷版式

从已有的 LaTeX 源文件提取作者和单位时，可运行以下命令。把输出放在 TyPiSet 稿件的一级标题与摘要之间。提取器处理常见的字面命令，遇到自定义宏、条件分支或跨文件定义时请先展开，再核对署名顺序、单位标记和作者脚注。

```sh
python papers/tools/bylines.py neurips main.tex
```

参数名对应 `examples/` 下同名的 SCSS 文件。双栏模板有 `aaai`、`sigconf`、`revtex`、`spconf`，单栏模板有 `neurips`、`amsart`、`elsarticle`、`article-print`。对照稿采用 Letter（612 × 792 pt），其中 `elsarticle` 使用 A4（595 × 842 pt）。这些样式用于对照具体稿件，会议和期刊的不同年份可能有不同要求。

比较分页时要指定同一套字体。含 Unicode 字符的稿件可能自动选用无衬线字体，改变行宽和换行位置。此处印刷版对照使用 Liberation Serif 的 Regular、Bold、Italic、BoldItalic 四个字面，分别传给构建命令的 `--font`、`--font-bold`、`--font-italic`、`--font-bold-italic`。

### 逐页叠图核对

把原版和导出稿分别放入两个目录，同一篇使用相同的 PDF 文件名。安装 PyMuPDF 后运行

```sh
python papers/tools/layout_compare.py originals rendered comparison.html
```

在浏览器打开生成的离线文件。红色来自原版，蓝色来自导出稿，重合的黑色文字会显示为黑色。两侧按同一比例从纸张左上角对齐，可独立切换页码来定位同一段落。先查看标题和作者基线、摘要起点、分栏边界，再检查图表、公式与后续正文的相对位置。预览以灰度图保存，颜色和细节应回到 PDF 核对。文件内含全文预览，请按原文许可使用。

作者与单位的 LaTeX 命令映射在 [bylines.json](tools/bylines.json) 中。新增映射时，`name` 指定姓名命令，`details` 指定单位命令，`contact` 可指定联系信息命令。支持用 `parts` 提取嵌套字段、用 `keys` 去掉键值式单位的字段名、用 `separators` 分隔同一命令中的多位作者。转换器负责保留分组和顺序，字形、栏数和标签由 [SCSS 版式](../examples/CONFERENCE.zh-CN.md#用通用属性组合论文版式) 控制。

正文对照时，应按原稿字族选择字体。后续复测在 Computer Modern 稿件中使用 Latin Modern，在 Times 稿件中对比 Nimbus Roman 和 Liberation Serif。可用 `text-wrap: pretty` 配合 `text-align: justify`，让嵌入字体的西文段落在词间距和断词之间选择换行点。公式的实际高度超过行框时仍会增加行距。

### Paragraph start diagnostics

With PyMuPDF installed, run
`python papers/tools/paragraph_positions.py bodies reference rendered positions.csv`.
Give each expanded LaTeX body and its two PDFs the same filename stem. Resolve
inputs, comments and conditionals before extracting the document body.
Run `python papers/tools/test_paragraph_positions.py` for the matcher tests.

The denominator comes from the source, including unresolved starts. The tool
compares normalized English prefixes against PDF lines without using position
to choose a match. It resolves references to simple numbered list items
from the source so that sentences referring to different items remain
distinguishable. A standalone reference does not count as a paragraph.
For unresolved prefixes it also tries the text without
TeX math alphabet spans, since the LaTeX prose omits inline formulas. This
keeps the first visible formula's origin when it starts a line. Ambiguous
or reused starts remain failures. A pass requires the
same page and horizontal half (a column proxy for these one- and two-column
papers), with both the first non-space glyph’s x and baseline y within 12 PDF points.
The CSV records page, right-half flag, x and y for each match. Review the
source boundaries and ambiguous lines before using this diagnostic for signoff.
Invisible spans such as TeX copy text are excluded from prefix matching.
A leading formula still contributes its origin to the measured position.
For run-in headings, a font change immediately after an exact normalized
source heading marks the start of the prose. A heading printed separately
requires no special handling. Macros, mathematical text and fragmented spans can
prevent matches or produce false starts.

### Author and abstract notes

When assembling an article from separately converted fields, pass an empty
list as `notes=` to `bylines(source, schema, notes=notes)`. Author markers stay
in the name fields. Append the collected definitions at the end of the body,
separated by blank lines. The bylines CLI prints the definitions after its
metadata fields. The Python API retains the old metadata-only behavior when
the list is omitted.

Use `extract_footnotes(abstract, macros, prefix="summary")` before cleaning
the abstract. It returns the marked text and a list of (identifier, text)
pairs. Emit the marked text as `@abstract` and append each definition as
`[^identifier]: text`. Separate prefixes keep these identifiers distinct
from body notes. The compiler numbers the notes in order of first use.

### Converting algorithmic floats

For a LaTeX `algorithm` float containing a line-oriented `algorithmic`
environment, include `@import algorithms` in the generated article.
The converter maps requirements, outputs, steps, nested loops and branches
to the package syntax. It emits `comments: inline` so a trailing comment
stays on the same step and a comment-only statement retains a step number.
The option is local to that algorithm. Other algorithms still use separate
remarks by default. Review custom macros and unnumbered steps manually.

### Appendix sections and multi-line equations

Pass the original `\appendix` command through to `convert_body`. It marks
subsequent numbered sections as `## Title {.appendix} {#original-id}`,
including sections separated by floats or equations. A heading may carry
a single CSS class before its optional ID. The class belongs to the section,
so `section.appendix > h2 { typiset-numbering: appendix; }` enables letter
numbering. For bibliographies preceding the appendix, use
`h1 { typiset-appendix-position: after-references; }`.

Import `align` when converting an equation containing an `aligned` environment.
For a single alignment axis the converter numbers only the middle row of a
numbered equation. Set `line-height` on `aligned` to control row spacing.
Tall formulas expand the row to fit both operands.

### Subfigure grids

For two to twelve captioned subfigures of equal fractional width, the
converter emits a column count such as `@panels #plots [columns=3] Results`.
The count is a default. A stylesheet can override it with `panel-columns`,
including in media queries for narrow screens. Mixed widths use automatic
layout. When several top floats fit together in a fresh column, the
paginator can move them together in source order and use the remaining
space for the next heading and its text.


For a single PNG or JPEG with a recorded pixel density, the converter uses
the original physical width and applies a standalone `scale` option before
downsampling. Without usable density metadata it retains the full-width
fallback. Native figure and table links already supply their names, so a
matching source prefix is removed only for a known destination.

Use `h1 { typiset-top-float-limit: 2; }` to limit the number of top floats
per column. The property accepts 1 through 32 or `auto` (the default,
limited only by space). It applies to in-column top floats. Spanning
figures have a separate queue. Media queries can change the limit.


### Wide tables and year citations

Before splitting tables wider than the 16-column limit, the converter
removes columns containing only blanks and span continuations. It keeps
the first column and every column containing data. To preserve a year-only
citation in a table, call `expand_year_citations(body, definitions, bbl)`
before conversion. Supply the source macro definitions and compiled natbib
bibliography. The function follows direct aliases of `\citeyearpar` and
keeps suffixes such as `2021a`. Unknown keys remain in the source.

For compacted numeric tables that fit in one panel, the converter gives
long row labels two flexible shares and sizes data columns automatically.
A top float spanning all columns can carry a complete table and caption
to the next page. Longer tables retain their ordinary row breaks.

Set `typiset-column-align: justify` on the article's `h1` to distribute
unused vertical space across heading gaps and adjacent prose paragraphs.
This preserves line leading and leaves final columns, forced breaks and
columns with excessive spare space alone. The default is top alignment.

### Numbered statements in LaTeX sources

For independent, document-wide counters declared with `\newtheorem` or
`\newdefinition`, call `envs, settings = academic_declarations(preamble)`.
Insert `settings` after `@article` and before the first
package command, and call `convert_body(body, macros, figures, environments=envs)`.
This handles standard academic titles even when the environment uses an
abbreviation. Statements may use document counters, reset at each section,
or share a previously declared counter. The converter preserves explicit proof titles and
statement anchors. Inline bold and italic tags inside package prose are
flattened to plain text.

A component selector such as `lemma > heading { typiset-run-in: auto; }`
joins a heading to the following text or emphasis block of the same command.
Use `typiset-run-in: normal-note` to set a trailing parenthesized note in
upright regular type while retaining the heading face for the label and
final period. Display-first statements keep a separate heading.

The position diagnostic recognizes numbered academic labels at a font
change. It checks the first prose glyph after that label. For a three-letter
opening word followed by math, a long paragraph can be located by its first
three letters plus the remaining prefix similarity check. If the first 60
letters are ambiguous, the diagnostic compares up to 140 letters before
rejecting the match. Neither pass uses PDF coordinates to select a candidate.

### Relative-width artwork and numbered section links

Bare groups of `\includegraphics[width=...\linewidth]` retain their relative
widths and explicit rows. The converter centers each row, estimates gutters
as a fraction of the line width, and falls back to the ordinary grid for
mixed units or overfull rows. EPS input requires Ghostscript (`gs`).
The rasterized group is stored as one full-width figure.

For an article with numbered sections, call
`resolve_wide_refs(markdown, numbered_sections=True)` on the complete
manuscript. Explicit Section references to known level-two and level-three
headings use native numbered links. References to unknown IDs are unchanged.
A run-in heading can set its first-line indent using `text-indent`.

A spanning top figure can carry a short caption note directly below the
caption. Split notes retain the normal continuation path. When two wide
floats cannot share a page, the engine can fill the area below the first
one with following prose before placing the second.

### Two-column letters with supplementary material

The reusable `examples/physics-letter.scss` style supports body paragraphs
before the first section and a full-width appendix heading after the references.
For a formatted bibliography, insert the comment-stripped LaTeX bibliography
from the source .bbl in place of the bibliography command before calling
`convert_body`. Build the resulting native references without a second
`--bib` input.

Pass `column_fraction=column_width / text_width` to `Figures` when the
print geometry is known. This converts text-relative widths in a single
column and column-relative widths in spanning figures to percentages.
Single-option bottom floats use the `bottom-` ID prefix and top-only tables
use `top-`. References are resolved after the entire body is converted.

Grouped equation arrays retain native sequential numbering. Lettered
subequation numbers and counter resets in supplementary material are not
reproduced yet.

When preparing paragraph fixtures, resolve literal false branches with
`choose_if(text, "false", False)` after stripping comments. A line occupied by
an inactive conditional must not create a new blank line. Likewise a float
inside a paragraph preserves prose continuity unless the author left a blank
line or inserted an explicit break. Counter definitions, standalone part
titles and displayed arrays are not body starts. Keep old reports when these
boundaries change and rescore both PDF versions against the same expanded
source. Unlocated paragraphs still count as failures.

### Compact two-column proceedings

`examples/compact-proceedings.scss` imports the conference layout with
grouped numeric citations, author-sorted references and compact algorithm
steps. Load all four faces of the same text family when comparing line breaks.
The `typiset-expansion` value is in thousandths of the nominal width (0–40).
Justified text can use this allowance during line breaking. The default is zero.

PDF figures use the first page's CropBox. The converter accepts
`keepaspectratio` with a relative width and preserves heading footnotes on
section and subsection titles. For line-oriented braced algorithms with
`SetKwInOut` or `SetKwInput`, include `@import algorithms`. Pass the LaTeX
preamble to `convert_body(..., preamble=preamble)` to resolve field names
and comment commands declared with `SetCommentSty`. Basic input, output, loop and
comment lines are supported. Arbitrary package macros still require review.

For paragraph comparisons, adjacent inline math expressions can share a
boundary such as `$x$$_i$`. Do not scan from that boundary to the next pair
of dollars as a display. Rerun the baseline with the corrected parser before
comparing scores.

### Mathematical paragraphs

With an explicit line height at least as large as the type size,
`typiset-math-leading: compact` reserves the upper fifth of the next em for
subscripts. Tall formulas increase the baseline distance when their bounds
exceed the remaining space. The default is `normal`. Check the result with
the selected text font, especially for capitals with accents.

The LaTeX converter balances formula-only enumerations in a `multicols`
environment down the columns of a display matrix. It supports default decimal
labels and the `(a)` and `\upshape (a)` forms. Mixed prose and math lists
still use the ordinary list converter. The PDF comparison can ignore a
generated parenthesized letter or Roman numeral in a list prefix while
measuring the first glyph of the marker.

Footnotes in statement and proof prose use the same call syntax as article
paragraphs. Put the definition outside the indented package body. The call
keeps its link when a run-in heading is joined to the paragraph. For LaTeX
proofs, the converter retains the explicit rows of an unnumbered `multline*`
as separate displays. The proof package places the closing mark on the last
display. The outer rows are centered, so their horizontal alignment may
differ from the original.
