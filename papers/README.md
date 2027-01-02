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

## 真实文档回归集

测试按独立来源计数，包含 18 份来源。README 示例和合成基准不计入。新增的 11 份完整来源及其许可见[样本说明](../tests/corpus/README.md)。

| 类型 | 接入量 | 自动检查 |
| --- | --- | --- |
| 中文技术文章 | 5 篇全文 | IR、FORMAT、CASCADE、PARSER、PAGING 在 595×842 和 280×540 下的全文汉字和拉丁字母顺序、代码清单数、行首行尾禁排标点 |
| 英文学术论文 | 5 篇 | AgentStop、VIS30K 和 3 篇 JOSS 论文。检查双栏、内部链接和参考文献，前两篇检查表题与表头距离，JOSS 检查浮动图与图注、栏界和选定引用 |
| 数学教材 | 2 本 | 每本整书原生重排两次，核对章节、独立公式、矢量边界、定理编号、证明起止和跨页抽取 |
| 软件技术手册 | 2 本 | Go 规范与汇编指南的目录、章节链接、代码缩进与文法字面量 |
| 长篇书籍 | 1 本 | 《傲慢与偏见》至少 300 页，核对索引与首、中、末抽页，检查局部编辑复用和全量重建一致性，Linux 监测峰值内存 |
| 多语言文档 | 3 篇 | 阿拉伯语、波斯语、印地语与拉丁字母混排，检查字体回退、缺字、全文逻辑顺序和版本号在标题中的绘制位置 |

在仓库根目录使用项目构建依赖和安装了 PyMuPDF 的 Python 3。首次准备字体需要联网，CI 使用同一份字体清单。已配置字体和编译器后可离线运行最后一条命令。

```sh
cmake -P tests/fonts.cmake
cmake -S . -B build -DBUILD_TESTING=ON -DTYPISET_TEST_FONT=test-fonts/NotoSerifSC.ttf -DTYPISET_SCRIPT_FONTS=test-fonts
cmake --build build --target typiset
ctest --test-dir build -L corpus --output-on-failure
```

应注册七组测试。若缺少 Python 或字体配置，某些组不会注册。符号字体也可用 `-DTYPISET_SYMBOL_FONT=/path/to/DejaVuSans.ttf` 指定。用 `-V` 查看警告、缓存复用和计时。短尾行警告不使测试失败。自动检查只覆盖表中列出的特征，原始版面对照仍见 [LAYOUT_DIFF.md](LAYOUT_DIFF.md)。

中文全文保留导航标签、标题、列表、表格和代码，去除链接目标与行内强调标记。代码围栏转换为原生清单，正文中的排版保留字符转为全角。测试直接从原 Markdown 建立预期字符序列。

中文全文转换和两篇原有论文的入口见 [real_documents.py](../tests/real_documents.py)，其余类别见 [corpus_test.py](../tests/corpus_test.py)。新增文档时请保留来源、许可和转换说明，更新校验清单，在 [Tests.cmake](../cmake/Tests.cmake) 注册并运行相关类别。

### 排版质量指标

运行 `ctest --test-dir build -R '^real_(articles|textbooks)$' -V`，每个文档和尺寸输出一行 `QUALITY` JSON。用 [layout_quality.py](../tests/layout_quality.py) 按页合并短尾行、孤行、重复标题编号、空白页、落在页尾两行内的章标题和外露的 TeX 间距指令。`counts` 是各项次数，`examples` 给出前五个不同页码，`clean_pct` 是未触发这些检查的页面占比。这个比例会随字号、版宽和分页而变，不能衡量公式数学等价性或整体视觉美感。

[教材样式](../examples/textbook.scss) 启用段落优化、章节另起页和定理分页约束。每种版面要求至少 55% 的页面未触发上述检查。空页、章标题位置、重复编号和外露指令另作检查。公式缩放低于字号的 80% 时导出器报告 `small-math`，按行单列，便于和未提供该诊断的旧版比较。[中文技术文章样式](../examples/technical.scss) 启用标点悬挂、字宽微调和段末最小宽度。两套样式均通过 `--style` 加载。

### 段落、章末分页与公式断行

教材的习题列表、定理类正文和证明正文共享段落样式。拉丁文本的整段断行支持弯引号和长破折号。两端对齐时以每个间隙增加 0.20em 为优选上限，超过时额外计罚。实际排版允许应急拉伸至 0.50em，以免产生过大的右侧缺口。

单栏等高整页在文档结束或强制分页前，对符合条件的整个区间做反向动态规划。优先最少页数，其次最小化各页剩余高度的平方和。末页仅对不足四分之一版心的部分加重惩罚。带浮动、续表或脚注的区间沿用原有分页逻辑。`QUALITY` 中的 `tail_fill_pct` 按页码记录各章开始前一页和书末页的内容下沿位置。按文字、矢量图和图片的最低点相对版心高度计算，排除页码。它是观察指标，未计入 `clean_pct`。

超宽公式在已有的顶层关系符和二元运算符断点之间选择最少行数，再比较各行剩余宽度平方和与断点惩罚。包括公式末尾在内超过 512 个候选位置时沿用逐行选择。不可拆分的整体仍允许缩放。

### 教材视觉回归与离线对照

运行 `ctest --test-dir build -R '^real_textbooks$' -V > build/textbooks.log`。每条 `QUALITY` 记录含独立的 `visual` 指标。几何单测可用 `ctest --test-dir build -R '^visual_quality$'` 运行。各项阈值取自这两本书的基线，换字体或版式后需要复核。

- 词间距用相邻英文词边界的距离除以正文字号，保留至少有三个有效间隙的行，排除非正间距和超过或等于 1em 的空隙。每份输出至少采集 20,000 个间隙，整体方差上限为 0.008 em²。
- 连续四行的词间空白各宽至少 0.27em，垂直方向共有至少 0.15em 的水平重叠，行距为 0.8 至 1.6em 时记作河流候选。每份输出最多允许 10 处。斜向空白、断词和公式附近的间隙可能漏检或误报。
- 公式通过居中的连续矢量路径估算，排除同一高度出现文字、上下缺少相邻文字或距离超过 3em 的组。采样组数至少为源稿独立公式数量的 80%。上下间距中位数均须在 0.5 至 1.5em 内，任一侧小于 0.25em 触发回归。分行或相连的公式可能被合并。该统计与检查公式完整性的 ActualText 测试互补。

使用 [textbook_compare.py](tools/textbook_compare.py) 生成离线对照页。第一个目录内应有四份原生导出 PDF，文件名为 `29785-390x540.pdf`、`29785-595x842.pdf` 以及同样两个尺寸的 `38769` 文件。最后一个参数为同批导出的测试日志，可省略，此时只显示逐页对照。测试临时目录会自动清理，单独导出时请沿用 [整书测试](../tests/corpus_test.py) 的字体、样式和公式预算。

```sh
python papers/tools/textbook_compare.py build/planned/books build/visual build/textbooks.log
```

打开输出目录中的 `index.html`。匹配依据为两侧共有、且只在原版一页出现的连续四词短语。候选页至少命中三组，按钮显示页码与命中数。每个重排页可对应多个原版页。点击空白或公式按钮可跳到待复核位置，坐标以重排页左上角为原点，单位为 pt。灰度预览图按等宽显示，不适合直接测量跨版本字号差异。

### 新旧版视觉指标对比

[固定基线](../tests/visual_baseline.json) 来自首次视觉扫描的四份教材 PDF。整书回归按书号与纸张尺寸查找基线，输出 `comparison.delta`（本次值减基线值）与 `comparison.regressions`。保留原有绝对阈值，另检查以下变化。词距方差相对增幅不得超过 5%，连续空白候选最多增加一处，过紧公式数不得增加，上下间距中位数各自的变化不超过 0.15em，两类采样量分别至少保留 95%。这些是本组教材的回归容差，其他文档应另建基线。

[教材样式](../examples/textbook.scss) 启用 20‰ 的横向微调预算。拉丁段落的 pretty 模式对相邻行的空格宽度变化计罚，按前一行选定的断点追踪重叠空白。计算以段落为界，每行检查 3 至 64 个间隙，第三行开始计罚，第四行加重。小于 40em 的窄栏降低可选断词的代价，对连续断词和空格后的短前缀另行计罚。单行无编号公式在底部有多余空间时，按公式升部和降部度量将一部分余量移至上方，保留原有行盒高度。显式上下内边距、编号和多行断开的公式沿用原位置。

### 数学混排与宽矩阵

行内公式宽度不参与文字微调。整段断行和空白估计都扣除公式的固定宽度，超出版心的单个公式仍可等比例缩小。数学字体的名义升部、降部与变换后轮廓的纵向范围取并集，曲线控制点也纳入保守边界。

独占一条公式的 `matrix`、`pmatrix`、`bmatrix` 在需要缩至原字号的 80% 以下时尝试按列分块。每块保留所有行，用 `col. 1:3` 等标识原列范围。首块携带原始 TeX 的 ActualText，末块保留原编号。布局时按目标版宽计算，宽版继续显示原矩阵。最多尝试 16 块，输入限 32 行、64 列。行列式、嵌套环境、空单元格、显式换行间距和非矩形输入沿用原有处理。没有可在正常字号下容纳的分块方案时仍允许缩放。
