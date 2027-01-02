# 会议论文模板

[English](CONFERENCE.md) · [全部示例](README.zh-CN.md)

这两篇示例用于撰稿和检查版面。正式投稿时请遵照具体会议的最新要求。作者、单位和数据均为示例。

| 模板 | 论文 | 重点检查 |
|---|---|---|
| [IEEE 会议](ieee.scss) | [传感器缓冲区容量设计](ieee.md) | 公式编号、证明中的交叉引用、算法、共用数据的表格与图表 |
| [ACM sigconf](acm.scss) | [小尺寸图表中的窄峰保留](acm.md) | CCS 和引文信息、Python 代码、裁剪子图、公式和结果表格 |

## 从空白稿开始

使用完整编译器，把首行的 `ieee` 改成 `acm` 即可创建 ACM 工程。目标目录必须尚不存在。编译器内置可编辑的论文、样式、审稿脚本和忽略构建产物的 Git 配置。

~~~sh
typiset init ieee my-paper
cd my-paper
typiset build paper.md paper.typs --style paper.scss
typiset export paper.typs paper.pdf --target 612x792 --format pdf
~~~

在工程内构建匿名稿时添加 `--script review.js`，另存为 `review.typs`。替换示例中的文献、联系方式和出版信息。每位作者单独写一行 `@author`，紧跟单位和邮箱，每行一个 `@affiliation`。版心足够宽时作者组并排显示，窄屏按源码顺序排列。窄屏下，若剩余空间不足，能在新页放下且未设置强制分隔的作者、单位和邮箱会一起移至下一页。先写完所有作者，再写摘要和关键词。

用 `@author [姓名](https://orcid.org/0000-0002-1825-0097)` 给姓名添加 ORCID 链接，请换成自己的号码。编译器离线检查连字符和末位校验码（包括大写 X），无法核实号码归属。PDF 作者属性只保留姓名，匿名审稿脚本会移除带链接的署名。

## 一次编译，多种尺寸

请在仓库根目录运行命令，并确保 PATH 中可找到 `typiset`。生成文件请勿提交到版本库。

~~~sh
typiset build examples/ieee.md ieee.typs --style examples/ieee.scss
typiset build examples/acm.md acm.typs --style examples/acm.scss
typiset export ieee.typs ieee-letter.pdf --target 612x792 --format pdf
typiset export acm.typs acm-letter.pdf --target 612x792 --format pdf
typiset export acm.typs acm-reading.pdf --target 540x720 --format pdf
typiset export ieee.typs ieee-phone.pdf --target 280x540 --format pdf
~~~

两套模板均提供双栏 Letter（612×792 pt）、双栏 A4（595×842 pt）和单栏阅读版（280×540 pt）。ACM 另有较宽的单栏校样（540×720 pt）。单栏校样默认仍然保留作者信息，需要另行匿名化。

## 改写论文

复制论文并修改编译命令的稿件路径。样式文件请与[共享样式](_conference.scss)放在同一目录。图片路径相对于稿件，移动 ACM 示例时请同时复制 [profile.png](profile.png)。以下最小示例可配合任一模板使用。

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

等宽表格可以直接粘贴 Markdown，无需导入包。用 `table` 选择器按目标设置字号、浮动和跨栏。跨栏或翻页时自动重复表头。需要题注、交叉引用或自定义列宽时使用 `@table`。

用 `:---` 左对齐、`:---:` 居中、`---:` 右对齐，每列至少三个短横线。续表表头和单元格换行后仍按该列对齐。

单元格内用 `A\|B` 表示普通竖线。行内公式如 `$|x|$` 或 `\(P(A|B)\)` 中的竖线无需 Markdown 转义。

~~~md
| Period | Records |
| :--- | ---: |
| 5 ms | 24 |
| 10 ms | 12 |
~~~

1. 在 `@article` 前导入领域包。全文只写一个标题，随后依次写作者、单位、摘要和关键词。替换联系方式，需要时可以多次使用单位字段。
2. 编辑时保持标识符稳定。用 `{#method}` 定义章节标识，用 `[#sizes]` 引用领域包对象。示例中的文献按首次引用顺序编号。使用 BibTeX 可参考[引文示例](citations.md)。
3. 在样式文件开头的 `@use` 中调整正文字号、Letter 页边距、标题字号和首行缩进。页面配置位于共享样式中。请避免在稿件中重复声明相同尺寸的 `@page`。
4. ACM 稿件应从 [ACM 计算分类系统](https://www.acm.org/publications/class-2012)选择分类词并写入 `concepts` 元素，再将主办方提供的出版信息填入 `publication`。匿名审稿前请检查署名和自引信息块。

## 公式编号与引用

独立公式中，`%` 从当前位置注释到行尾。输出百分号请写 `\%`。注释中的标签不占用公式编号。

命令和左花括号之间、标签两侧均可留空格，例如 `\eqref { energy }`。独立公式内的 `\label` 参数可以另起一行。标签名内部不能有空白。

带标签的独立公式与 `@align` 各行按源码顺序连续编号，未标记的独立公式不占号。用 `\eqref{delta}` 引用独立公式。对于标为 `#position` 的推导行，写 `\eqref{position}` 显示“(3)”，写 `[#position]` 显示“公式 3”。推导行 ID 与独立公式标签不可重名。参见[混合公式示例](mixed-equations.md)。

Markdown 独立公式（`$$` 或 `\[`）中不超过 96 个字符的 `\label{delta}` 也会标识 XML 公式节点。用 `[#delta]` 显示本地化编号，用 `[位移](#delta)` 自定义链接文字，在 SCSS 中用 `equation[ref="delta"]` 选中公式。请保持全文 ID 唯一。参见[独立公式链接](display-links.md)。

`@align` 默认按首个顶层关系符（如 `=`、`<`、`\leq` 或 `\approx`）对齐。手写一个 `&` 可指定其他对齐位置。`%` 开始的注释不占号，百分号写成 `\%`。参见[误差界示例](aligned-bounds.md)。JS 解析器可对裸公式调用 `typiset.math.splitAligned(tex)` 得到 `{left, right}`。

在中间步骤的行尾写 `\notag` 或 `\nonumber`，该行不显示编号，也不占号。无编号行不能设置 `#id`。整组都不编号时，公式可使用完整栏宽。参见[选择性编号示例](selected-equations.md)。

首行写完整公式，后续行用 `&=` 或 `&\leq` 开头即可沿用对齐位置，省去重复的左侧表达式。中间行末可写 `\notag`，最后一步可在行首标 `#id`。参见[连续推导](continuation.md)。

编号行也可在行末用 `\label{bound}` 代替行首 ID。两种写法都支持 `\eqref{bound}` 和 `[#bound]`。

在独立公式中设置唯一标签。正文中的引用可以点击跳转到公式，也可以先引用后定义。Markdown 表格和 `@table` 的单元格、续表表头中的公式编号也支持跳转。单页导出保留页内跳转。

~~~md
The total energy follows from \eqref{energy}.

$$E = mc^2 \label{energy}$$
~~~

## 出版前检查

- **IEEE** 的 [DCAS 作者指南](https://ewh.ieee.org/soc/cas/dallas/dcas2014/authors_kit.pdf)展示了一个 Letter 双栏实例，正文字号 10 pt，栏宽 3.5 英寸，栏间距 0.25 英寸。此处草稿的四边页边距均为 45 pt，栏宽 252 pt，栏间距 18 pt。请核对具体会议要求的页边距、栏间距、标题编号、篇幅、隐藏页码规则和 PDF 检测流程。一级标题使用罗马数字，摘要排在第一栏。
- **ACM** 的 [LaTeX 作者指南](https://www.acm.org/binaries/content/assets/publications/taps/latex-best_practices-06-may-2020.pdf)区分审稿稿件与论文集版式。可用 9 pt 双栏版和单栏校样检查视觉效果。[ACM 投稿示例](https://authors.acm.org/binaries/content/assets/publications/taps/acm_layout_submission_template.pdf)列出了元数据字段。此处的 CCS 和引文信息以可见文本呈现，编译器不会生成正式出版元数据、版权声明或 TAPS 源文件包。请使用会议要求的正式模板变体和提交流程。
- **共同检查项** 包括嵌入字体、标题与题注样式、分页、页眉页脚、交叉引用、图片描述和印刷对比度。示例使用引擎默认 PDF 字体，IEEE 印刷版隐藏页码，页数可能与出版社校样不同。

## 匿名审稿预览

将下列命令中的 acm 换成 ieee 即可生成 IEEE 预览。IEEE 使用 612x792。脚本将模板前置区的作者替换为匿名占位，删除单位及单行 publication。请人工检查致谢、自引、图像、文件属性和补充材料。

~~~sh
typiset build examples/acm.md review.typs --style examples/acm.scss --script examples/review.js
typiset export review.typs review.pdf --target 540x720 --format pdf
~~~

## 调整版面

给附录写上 `## Appendix {#appendix}`，下例让它在印刷稿另起一页。条件比较整页尺寸，单位为整数 pt。逗号表示满足任一条件，and 表示同时满足。

~~~scss
h1 { text-wrap: balance; }
#appendix > h2 { break-before: page; }
section > p { line-height: 12pt; margin-bottom: 2pt; }
@media (max-width: 360pt), (width: 540pt) {
  #appendix > h2 { break-before: auto; }
  section > p { line-height: 15pt; }
}
~~~

- 长度支持 pt、pc、in、cm、mm、px，按 96 px 对应 72 pt 换算，四舍五入到整数 pt。字号和行高继承。相邻正外边距取较大值，换栏处丢弃。
- 两套模板的正文使用 `text-wrap: pretty`。行数相同时，优先减少过大的词间距，并尽量避免末行只剩一个短词。使用 `auto` 恢复流式断行。此选项不自动给英文单词加连字符。
- `text-wrap: balance` 对拉丁文本优先减少行数，再平衡行宽。复杂文字和超预算段落沿用原断行。`text-align` 支持 auto、left、center、right、justify。打印正文使用 justify，在词间空格或允许拉伸的中日韩文字间隙分配剩余宽度，末行保持自然间距。页面宽度不超过 360 pt 时，模板改用 auto 限制过大的间距。
- 在 `@page` 中按纸型设置栏间距 `column-gap`（0–72 pt，默认 16 pt，IEEE 使用 18 pt）。装订线用 `gutter` 单独设置。媒体条件匹配后，`h1` 上显式声明的 `column-gap` 覆盖页面默认值。标题同时控制页码 `typiset-folio: auto | none`。摘要和关键词使用 `column-span: none` 进入正文栏，通栏内容应写在前面。双栏稿用 `panels > heading, panels > image { column-span: all; }` 通栏并排显示子图，表格可用 `table > heading, table > thead`。前后正文分别平衡栏高。通栏块按文稿顺序放置，不会自动浮动。
- 标题静态编号 `typiset-numbering` 支持 decimal、upper-roman 和 upper-alpha。整篇 PDF 带层级书签，单页导出省略书签。文献中 `DOI 10.1093/comjnl/27.2.97` 这样的短标识符链接到 doi.org。
- 正文段落和标题使用 `break-before: column | page | auto`。设置 `break-after: column` 或 `break-after: page` 让下一个块另起一栏或一页。换栏与换页同时出现时优先换页，文末不会因此产生空白页。用 `break-after: avoid` 让标题与后文相连，`break-inside: avoid` 尽量保留短段落，超过一整栏时允许拆分。

## 检查嵌入字体

在构建命令中加入 `--font /path/to/NotoSerif.ttf --font-italic /path/to/NotoSerifItalic.ttf`，替换为本机字体路径。有配套粗体文件时用 `--font-bold` 指定。编译器会对正文及生成的标签进行字体子集化。导出 PDF 时，ASCII 标签可按预留宽度调整。缺少适用字体时，仍可能使用 PDF 标准字体。请检查最终文件中的字体嵌入状态、代码对齐及会议要求。

## 栏底脚注

在正文段落中写 `计时从首次采样开始。[^clock]`。空一行，单独写 `[^clock]: 时间戳使用同一设备时钟。`。首次引用决定编号，重复引用链接到同一条脚注。脚注支持行内公式，可按实际行高跨栏或跨页。正文引用与第一条脚注的首行必须能同栏放下。同一行引用多条脚注时，后一条会等前一条排完再开始，必要时移到下一栏或下一页。嵌套、重复定义、未定义或未使用的脚注会报错。

点击栏底的脚注编号可跳回正文首次引用该脚注的位置。重复引用共用同一条脚注。单页导出时，如果跳转两端均在本页，返回链接仍可用。

多个定义可以连续逐行书写。用 `footnote[ref="clock"] { font-size: 8pt; }` 单独设置字号，也可用 `@media (max-width: 360pt) { footnote { font-size: 10pt; } }` 适配窄屏。默认脚注字号比页面正文字号小 2 pt，最小为 6 pt。正文段落选择器不再匹配脚注定义。脚注链接换行后仍可点击，按页导出时也会保留有效链接。

两个模板均用 `footnote { text-indent: 12pt hanging; }` 让脚注续行缩进。脚注继承正文的比例行距，不继承固定行距和段落缩进。可用 `footnote { line-height: 14pt; text-indent: 0; }` 设置固定行距并让各行左侧对齐。

分栏与跨栏内容切换时，后续内容可利用已有脚注上方的空白。各栏脚注区中最高的上边界限定可用空间。空间允许时，跨栏前后的多组脚注可共用一页。各组保留原栏宽，按正文引用的先后顺序从上到下排列。强制分页会重置脚注区。

## 图表浮动

图注内可写交叉引用、文献引用和 Markdown 链接，例如 `![相关方法见 [@knuth1984]。](profile.png) {#trace}`。图片路径按原文读取。编译[图注示例](caption-links.md)时请指定会议样式表并加上 `--bib references.bib`。

用 `![信号](profile.png) {#wide-trace}` 为插图命名，在图前或图后写 `见 [#wide-trace]。` 即可生成带编号的链接。Markdown 插图与 `@figure` 共用编号。两套会议模板会在宽度至少为 540 磅的目标上将 ID 以 `wide-` 开头的图通栏排版。

单独一行的 `![采样曲线](profile.png)` 可以用 `figure` 选择器设定样式。下面的规则让图注居中，在 Letter 和 A4 双栏页面上将每个父节点下的首图通栏，其余插图保持单栏宽度。窄屏下所有图片均适应正文宽度。

~~~scss
figure { font-size: 11pt; text-align: center; }
@media (min-width: 595pt) {
  figure:first-of-type { column-span: all; font-size: 8pt; }
}
~~~

可以直接在 `figure`、`panels` 或 `table` 等 DSL 环境上设置 `float`。图片、绘图、子图组首张图片或表头上的声明优先，包括 `float: none`。用 `top` 或 `bottom` 分别放到栏顶或栏底。栏底的脚注先占位。用 `auto` 保持原位，空间不足时允许后文补白并把图表推至下一栏。默认 `none` 按源码顺序排版。图表与相邻的包题注一起移动。超出整栏的长表保留换栏和重复表头。仅当后续正文有合法断点时才补白，不跨越强制分栏、另一浮动对象或章节标题。

~~~scss
@media (min-width: 595pt) {
  figure { float: top; }
  table { float: bottom; }
}
~~~

## PDF 文档属性

整篇导出将稿件标题、作者、摘要和关键词同时写入 PDF Info 和 XMP。每个 `@author` 对应一个有序作者条目，逗号或分号分隔关键词。作者与摘要取自脚本处理后的内容。使用审稿脚本时，作者字段仅保留匿名占位。公式在属性里用省略号标示。单页抽取省略整篇元数据。出版社分配的 DOI、授权信息和投稿系统所需的数据仍需自行核对。

## 编辑器预览

~~~cpp
#include <typiset/article_session.hpp>

typiset::ArticleSession preview(typiset::compile("@article\n# Paper\nAlpha\n\nBeta"));
auto initial = preview.reflow({612, 792});
auto paragraph = preview.document().blocks.at(1);
paragraph.text = "Updated paragraph.";
preview.replace_paragraph(1, paragraph);
auto updated = preview.reflow({612, 792});
~~~

会话对同一目标缓存正文测量结果，默认预算 8 MiB。替换已编译的完整段落，保持内联偏移和锚点有效。修改树结构、编号或字体资源后重建会话。四分之一的预算用于缓存分页决策。重排时，若断栏所检查的行仍匹配，就复用断点。被推迟的浮动块重新排版，链接重新生成。`reused_page_plans()` 和 `computed_page_plans()` 分别统计复用和重算的页面片段数。一张跨栏图可能把同一页分成多个片段。BookReader 默认缓存最多 32 个已索引页面记录、4 MiB 数据。用 set_page_cache_bytes(0) 关闭。

跨栏、跨页的 DOI 链接各段均指向完整地址。解析地址最多 512 个 ASCII 字节，含 `https://doi.org/` 前缀。单行放不下的标识符可以在已有的斜杠、下划线或连字符后换行。

### 英文自动断词

两套模板的正文均启用 `hyphens: auto`。该属性可继承，默认值为 `manual`，可对专名或其他语言的段落单独关闭自动断词。内置美式英语规则处理由 5 至 64 个 ASCII 字母组成的普通单词，跳过全大写缩写、大小写混合的标识符、链接文字和代码块。配合 `text-wrap: pretty` 时，若每个词间隙的额外宽度不超过一个自然空格，就保留整词断行方案。否则允许在词内断行，并预留行尾连字符的宽度。

稿件保留原始拼写。PDF 将自动添加的连字符标记为空 `ActualText`。支持该标记的提取工具会忽略这些字符，保留 `well-known` 中原有的连字符。复制的文字中可能仍有换行。重排归档文件时请使用支持该属性并内置相同规则的阅读器。断词数据来源和分发声明见 `third_party/hyphen/en_us.hpp`。

### 续页页眉

在 `h1` 上设置 `typiset-running-head`，默认值为 `none`。ACM 示例在页面宽度达到 540 pt 时使用 `title` 显示论文标题。选择 `section` 时，页眉使用该页首个二级标题。没有新章节时沿用最近的章节名，首章之前使用论文标题。首页不显示页眉。页眉在上边距内单行居中，必要时将字号缩小至 6 pt，仍放不下则省略。页眉不影响分页，也不会添加书签。

```

设置 `break-inside: avoid` 的普通段落如果能放进空栏，会尽量整段移动。段落高于完整一栏时，按 `orphans` 和 `widows` 规则拆分，使正文能从标题下方开始。

对于 `proof { break-inside: avoid; }` 这类多段环境，显式分页或分栏会将环境分成独立的组。每组能放进空栏时尽量保持完整，超高时允许拆分，保留标题与正文的局部约束。

默认情况下，排版引擎会平衡每组末尾各栏的高度，强制分页前也会平衡。设置 `h1 { column-fill: auto; }` 可按顺序排满每栏。设置 `column-fill: balance` 可恢复默认行为。显式分栏仍会直接进入下一栏。
@media (min-width: 540pt) {
  h1 { typiset-running-head: section; }
}
```

### 页边距

`@page` 中的 `margin` 支持 CSS 顺序的一至四个值。两个值依次指定上下、左右，三个值依次指定上、左右、下，四个值依次指定上、右、下、左。随后声明的 `margin-left`、`margin-right`、`margin-top` 或 `margin-bottom` 可单独覆盖对应边。省略简写时须指定全部四边。装订线额外占用奇数页左侧和偶数页右侧空间，页码相对版心居中。

ACM 阅读版采用 `margin: 48pt 54pt 60pt`。等边距配置沿用原有编码，非等边距需要支持扩展配置的阅读器。栏数字段写入标记 `0x4D47` 后依次存储右、下、左边距及实际栏数，原边距字段存储上边距。

页面长度支持 `pt`、`pc`、`mm`、`cm`、`in` 和 `px`（每英寸 96 px），纸张宽高在归档和 PDF MediaBox 中保留至 0.001 pt，目标编号、页边距、字号及排版坐标仍使用整数点。以 595 × 842 目标为例，A4 导出为 595.276 × 841.890 pt，显式声明的 `595pt 842pt` 则保留整数尺寸。非整数纸张宽高需要支持扩展编码的阅读器。单个长度表示正方形纸张，两个长度依次表示宽和高。也可使用 A3、A4、A5、Letter、Legal、Ledger 等纸型，并选配 `portrait` 或 `landscape`。例如 `size: A4` 和 `size: 210mm 297mm` 对应相同的 595 × 842 pt 目标。

### 行距

用 `line-height: 1.2` 继承倍数，`line-height: 14pt` 指定固定行距，`line-height: normal` 恢复自然行距。无单位倍数支持 0.001 至 8，保留三位小数，在目标字号确定后计算。脚注按较小的脚注字号应用倍数，不沿用正文固定行距。引擎在段内按累计距离取整，9 pt 字号的 1.2 倍行距跨五个间隔恰好为 54 pt。最小行距为字号加 1 pt，高公式可额外撑开行距。

### PDF 兼容性检查

安装 Python 包 `pikepdf` 和 `pypdfium2` 后，在构建目录运行 `ctest -R paper_pdf_compat -C Release --output-on-failure`。CTest 会生成两套论文及其匿名评审版本，关闭自动修复检查 PDF 结构，再用 PDFium 逐页渲染并提取正文。缺少这些可选包时将跳过该检查。若接收方缺少兼容字体，可在构建时添加 `--font NotoSerif.ttf --font-italic NotoSerifItalic.ttf` 嵌入字体子集。更换字体可能改变断行。

### 粗斜体

字重和倾斜分别级联。可用 `term { font-weight: bold; font-style: italic; }` 强调术语，单独设置 `font-style: normal` 只会取消斜体。使用 PDF 基础字体时，粗斜体采用 Times-BoldItalic。嵌入字体时可在 `--font`、`--font-bold`、`--font-italic` 之外添加 `--font-bold-italic BoldItalic.ttf`。静态字体需提供对应字面。可变字体子集请求 700 字重以及斜体或倾斜轴。缺失的样式可由渲染器模拟。编译时会为条件块样式预留所需字符，阅读器选择目标后再应用。

### 跨栏与跨页的孤行控制

两套模板的打印正文使用 `orphans: 2; widows: 3;`。拆分段落时，原栏底部至少保留两行，下一栏或下一页顶部至少保留三行。页面宽度不超过 360 pt 时，模板把 `widows` 调整为 2。两个属性均可继承，默认值为 2，接受 1 至 255 的整数。如果整个空栏也无法满足要求，引擎会放宽限制，避免排版停滞。

### 同时引用多篇文献

写作时可以使用 `[@knuth1984; @knuth1997]`，也可以用逗号分隔。数字制显示为各自可跳转的 [1], [2]。使用 `@cite-style author-year` 时，同组显示为 (Knuth, 1984; Knuth, 1997)。同组重复键只显示一次，保留输入顺序。每条文献保留独立的 `ref[target="knuth1984"]` 样式和跳转目标。每组最多 256 项。叙述式引用如 `[+@knuth1984]` 请单独书写。

在本目录运行 `typiset build citation-groups.md groups.typs --bib references.bib` 编译[组合引用示例](citation-groups.md)。将 `@cite-style numeric` 改成 `@cite-style author-year` 可比较两种格式。

在 Markdown 表格和 `@table` 的单元格内可写 `[@knuth1984, p. 97]` 或 `[@hopper1952; @knuth1984]`。表格与正文共用文献编号和跳转目标。用 `typiset build table-citations.md tables.typs --style ieee.scss --bib references.bib` 编译[对比表示例](table-citations.md)。

单元格内还可以写 `[源码](https://github.com/elite-lang/Lex)`、`[方法](#method)`、`[§method]` 或 `[#figure-id]`，同一行不需要出现文献引用。参见[表格链接示例](table-links.md)。

单页写作 `[@knuth1984, p. 97]`，组合引用中可写 `[@hopper1952; @knuth1984, pp. 97-99]`。作者年份制的叙述式引用也支持 `[+@knuth1984, p. 97]`。点击页码会跳转到对应的参考文献条目。同一来源的不同页码共用一个文献编号。页码范围要求两个递增的正整数。

IEEE 示例使用 `p { typiset-citation-ranges: compact; }`。以逗号和空格分隔的三个或更多连续递增编号会合并成 `[1]-[4]` 这样的范围。两个端点均可点击，参考文献表保留全部四条记录。带页码的引用会中断范围，作者年份制保持原样。若希望逐项显示链接，使用默认值 `none`。该属性在分页前生效，请写在目标条件之外。

使用 `p { typiset-citation-ranges: grouped; }` 可将多条数字引文排成 `[1, 2, 3]`，每个数字保留独立链接。含页码等定位信息的引文保留独立方括号。

### 无编号章节和附录

使用 `## 致谢 {#acknowledgments}` 或 `## 数据可用性 {#data-availability}`，该节及其子标题均不编号。每个附录使用以 `app-` 开头的唯一标识，例如 `## 复现步骤 {#app-reproduce}`，正文用 `[#app-reproduce]` 引用。模板通过 `section[id^="app-"] > h2` 选中标题，再应用 `typiset-numbering: appendix`。附录从 A 独立编号，到 Z 后接 AA。其他标题可用 `typiset-numbering: none` 取消编号。两类标题都会保留在 PDF 书签中。

### 审稿行号

在 `typiset init` 创建的项目中执行

```sh
typiset build paper.md review.typs --style paper.scss --script review.js --line-numbers continuous
typiset export review.typs review.pdf --target 612x792 --format pdf
```

将 `continuous` 换成 `page` 可逐页从 1 开始。省略脚本即可保留署名。也可在 SCSS 中设置 `h1 { typiset-line-numbers: page; }`，可选值还有 `continuous` 和默认值 `none`。命令行选项会在样式表末尾追加 h1 规则。行号在分页后按阅读顺序标注正文段落，跳过标题、独立公式、表格、图注和脚注。左页边至少需要 4pt 加上每位数字 4pt 的空间，双栏时右页边也要预留相同空间。暂不支持三栏及以上。匿名投稿前请人工检查致谢、链接和正文中的身份信息。

### 匿名审稿时隐藏致谢

在行首写二级标题 `## 致谢 {#acknowledgments}`。审稿脚本会用通用标题和提示替换该节及其子节，保留标题锚点，遇到下一个二级标题恢复正常输出。为了使正文引用继续有效，脚本保留全局 `@ref` 和脚注定义，请另行核查。没有这一标识的标题仍然可见。脚本不能保证完全匿名。

### 悬挂缩进

相邻兄弟选择器 `section > h2 + p` 匹配同一父节点下紧跟标题的段落。空行不影响相邻关系，表格、公式或列表会隔开两个节点。两个模板只对紧跟标题的段落取消首行缩进。要调整表格后正文的间距，可写 `table + p { margin-top: 6pt; }`。即使表格浮动，选择器仍按 XML 顺序匹配。

使用 `reference { text-indent: 16pt hanging; }` 可让首行顶格，后续各行缩进 16pt。手机模板使用 20pt。普通的 `text-indent: 8pt` 只缩进首行，`text-indent: 0` 则让各行对齐。两种写法均可继承，支持目标条件，最大长度为 100pt。在很窄的栏中，排版引擎会尽量保留至少两倍字号的可用宽度。

IEEE 和 ACM 模板使用 `reference { break-inside: avoid; }`，尽量让每条短文献排在同一栏或同一窄屏页面内。单条文献超过整栏高度时仍可跨栏或跨页续排。若允许普通文献在行间分栏，可在引入模板后加上 `reference { break-inside: auto; }`。

点击参考文献条目前的方括号编号可返回正文中第一次显示该编号的位置。被压缩范围省略的编号只有在其他位置单独出现时才生成返回链接。单页导出会省略指向其他页的返回链接，即使本页也有后续引用。作者年份制的 BibTeX 条目可点击第一个出版年份返回首次引用，点击范围包括 `2024b` 等年份后缀。题名、期刊信息和访问日期中重复出现的年份不会额外生成返回链接。

自动生成的参考文献标题可用 `h2.bibliography` 单独设置样式，不会复制第一章的专属规则。若需另页开始参考文献，可写 `h2.bibliography { break-before: page; }`。只有实际引用了文献才会排出标题。 没有引用时，自动标题也不参与 CSS 匹配，源文献记录仍可通过选择器匹配。手写的 `<h2 class="bibliography">` 是独立节点，与自动标题共享类选择器。

### 软件和数据链接

使用任一会议样式表编译 `software-references.md`。在同一条 `@ref` 中用空白分隔多个链接。每个 DOI 或支持的 HTTPS 地址都能独立点击，跨栏时仍然有效。可写 `DOI 10.1093/comjnl/27.2.97`、`doi:10.1093/comjnl/27.2.97` 或完整的 doi.org HTTPS 地址。还支持 GitHub、GitLab、Zenodo 的 `/records/` 以及 arXiv 的 `/abs/` 和 `/pdf/`。路径可使用 ASCII 字母、数字、斜杠、点、连字符、下划线和波浪号。其他域名、带查询参数或片段的地址及超过 512 字节的地址保留为纯文本。编译器不会联网检查资源是否存在。

用 `[本次实验](#run)` 或 `<a href="#run">本次实验</a>` 自定义内部链接文字。目标可以是后文的章节、表格或有编号的步骤。可用 `a[href^="#"] { font-style: italic; }` 设置内部链接样式。目标不存在时编译报错。单页导出保留文字，去掉指向其他页的跳转。

正文可写 `[词法分析器](https://github.com/elite-lang/Lex)` 或 `<a href="https://github.com/elite-lang/Lex">词法分析器</a>`。两种写法都生成行内 `a` 元素，可用 `a { font-weight: bold; }` 设置文字样式。链接文字使用纯文本，目标使用支持的 HTTPS 地址。显式指定不支持的 HTTPS 地址会导致编译失败。换行后每一行都链接到同一个地址。

### BibTeX 软件和数据

下面的多语言样例使用虚构记录。请选择覆盖作者名和标题的字体。

```sh
typiset build artifacts.md artifacts.typs --style acm.scss --bib artifacts.bib --font NotoSerifSC.ttf
typiset export artifacts.typs artifacts.pdf --target 612x792 --format pdf
```

软件和数据集使用 `software` 或 `dataset`，可填写 `version` 和 `publisher`。技术报告使用 `techreport`、`institution` 和 `number`。arXiv 预印本可用 `misc`，设置 `archivePrefix={arXiv}` 并在 `eprint` 中写入带版本的编号。在线资源可填写 `url` 和 `urldate`。相同的标准 DOI 和 arXiv 地址只显示一次。机构作者可使用 `organization`。缺少 year 时，date 可写为 YYYY、YYYY-MM 或 YYYY-MM-DD。字段为纯文本，软件、数据集、版本和访问日期标签跟随论文语言。使用 `@article zh-CN` 可生成中文标签。姓名、标题和链接保留原文。

作者年份制中，如果显示的作者标签与年份都相同，则按首次引用顺序添加后缀（a 到 z，之后为 aa）。未引用的条目不参加编号。正文和文末年份后缀一致，页码保持原样。示例先引用 2.1 版，再引用 2.0 版，因此分别显示为 2025a 和 2025b。

### 文末作者姓名

IEEE 样例使用 `reference { typiset-bib-names: initials; }`，ACM 使用 `full`。默认值 `source` 保留经过 BibTeX 文本规范化的原始作者字符串。这个静态属性仅影响导入的文献。用 `de La Cruz, Jean-Paul` 明确姓氏，`Smith, Jr., Anna Maria` 表示姓名后缀，`author = {{Research and Design, Inc.}}` 保留机构全名。可能产生歧义的姓名建议明确用逗号分隔姓和名。仅提供首字母时无法还原全名。可用 `--bib references.bib` 配合两套会议样式表分别编译 `citation-groups.md` 进行比较。

### 参考文献格式

使用 `reference { typiset-bib-style: ieee; typiset-bib-names: initials; }` 或 `reference { typiset-bib-style: acm; typiset-bib-names: full; }`。这两种静态预设适用于英文论文中从 BibTeX 导入的期刊文章、会议论文和书籍。期刊填写 `journal`、`volume`、`number` 和 `pages`，会议填写 `booktitle`，书籍可填写 `edition`（例如 `2nd`）、`publisher` 和 `address`。默认样式、中文稿件和其他文献类型沿用通用格式。手写 `@ref` 条目保留原文。正文引用编号独立设置。投稿前请按具体会议的要求核对。

### 文献排序

在论文样式表中加入 `h1 { typiset-bib-order: author; }`。默认值 `citation` 按首次引用排序。使用 `author` 时，依次比较各作者姓氏、年份、作者原文、标题和文献键。手写条目按原文排序。比较使用转为小写后的 Unicode 字符串，不按拼音或特定语言的字典规则排序。文献编号对应文末位置，正文引用组保留输入顺序，年份后缀仍按首次引用分配。此属性在分页前生效，请放在媒体规则之外。可运行 `typiset build citations.md sorted.typs --style author-order.scss --bib references.bib`。

### 拼音排序

使用 `h1 { typiset-bib-order: pinyin; }` 通过 ICU 转写姓名，忽略空白、大小写和声调。请核对多音姓氏，例如为单宁填写 `sortname={Shan Ning}`。作者排序和拼音排序均支持 `sortname`、`sortyear` 和 `sorttitle`，这些字段不会印到纸面上。若需跨 ICU 版本保持一致，可在 `author` 模式下明确填写拉丁字母排序名。编译器自动检测 ICU 的 uc 和 i18n 库，或 MSVC 的 Windows SDK ICU 库。指定 `-DTYPISET_PINYIN=OFF` 或未检测到 ICU 时，选择拼音排序会报错。读取编译后的页面无需转写。

```sh
typiset build pinyin.md pinyin.typs --bib pinyin.bib --style pinyin.scss --font NotoSerifSC.ttf
typiset export pinyin.typs pinyin.pdf --target 595x842 --format pdf
```

### 独立阅读器验证

运行完整 CTest 测试并构建独立阅读器后，在仓库根目录执行 `python tests/paper_reader.py build-reader/typiset build`。Windows 使用 `build-reader/Release/typiset.exe`。最后一个参数也可以指向从其他系统复制的会议论文 TYPS 文件和对应 PDF 样张所在目录。测试逐字节比较十份整篇 PDF，并核对按索引导出的单页文字、渲染和页内链接。文本提取测试请使用 CI 固定的 PyMuPDF 1.26.7。Ubuntu 上的 PyMuPDF 2.3 在两份混排基准样稿中反向提取了一行阿拉伯文。安装 pikepdf 和 pypdfium2 可运行额外的文件结构与渲染检查。

### 让短证明保持在同一栏

使用 `proof, theorem { break-inside: avoid; }` 可让环境标题、各段文字和独立公式尽量保持在一起。两套会议模板在宽度达到 540pt 时为证明、定理、引理、推论、命题和定义启用这项规则。各个环境独立处理，显式换栏或换页优先，超长证明仍可跨栏。可运行 `typiset build proofs.md proofs.typs --style ieee.scss`。

### 证明前后的换栏与换页

使用 `--style proof-breaks.scss` 编译 `proofs.md`。在 612×792 页面中，乘积引理从右栏开始，下一节从第二页开始。280×540 的手机页面不启用这些强制断点。设置 `theorem { break-after: avoid; }` 可让定理末行尽量与下一块保持在一起，适合紧接证明的定理。环境上的 `break-before` 仅作用于首块，`break-after` 仅作用于末块。显式换页优先于换栏，两者均优先于避免断开。

### 跨栏环境

使用任一会议样式表编译 `wide-proof.md`。当页面宽度达到 540pt 时，给定理、引理、证明、算法或表格使用以 `wide-` 开头的标识即可请求通栏排版。也可自定义 `theorem#wide-gap { column-span: all; }`。规则作用于领域包生成的直接子块，包括标题和独立公式，环境结束后恢复原有栏宽。可用 `proof > p { column-span: none; }` 覆盖组内段落的设置。表格单元格和组合子图仍共享各自的布局容器。

## 贡献列表与实验步骤

顶层条目顶格写。连续使用同一种标记的条目组成一个列表，编号从首项指定的数字开始。有序列表用 `1.` 或 `1)`，无序列表可用 `-`、`+` 或 `*`，统一显示为短横线。空行结束列表。两个模板分别通过 `ol > li` 和 `ul > li` 设置悬挂缩进。缩进的正文续接当前条目。缩进列表标记即可创建子列表，退回之前的缩进位置会继续该层编号。最多支持八层，制表符按四列对齐。每深入一层默认增加 16 pt，最大缩进为栏宽的三分之一。可用 `ol > li > ul > li { margin-left: 12pt; }` 指定相对栏边的总缩进。

在论文里写 `## Method {#method}` 后，可以用 `[§method]` 引用章节编号，用 `[#method]` 引用标题，均可前向引用。同一个第二节在 IEEE 模板下显示为 **Section II**，在 ACM 下显示为 **Section 2**。无编号章节请引用标题。示例见 `protocol.md`。

用 `[§protocol, §archive]` 同时引用多个有编号的章节。按书写顺序保留每个 ID 第一次出现的位置，各编号分别链接到对应标题。每组最多可写 256 项，重复项也计入上限。

~~~md
1. Collect measurements.
   - Record latency.
   - Record throughput.
1. Compare the two models.
   Repeat each trial five times.

- Report accuracy.
- Include confidence intervals.
~~~

参见 `protocol.md`。在有序条目首行末尾加 `{#measure}`，即可在正文任意位置用 `[#measure]` 引用。连续的有序层级组成**步骤 2.2** 这样的编号，遇到无序父级后重新计算路径。可用 `li#measure` 单独设定样式，用 `[#prepare, #report]` 同时引用多个步骤。

两个模板都用 `li:has(> ol, > ul) { break-after: avoid; }` 尽量让父项和首个子项留在同一栏。目前 `:has()` 支持最多 64 个直接子标签名，每个名称前写 `>`，整体按一个标签计算优先级。若允许某一步之后断栏，可写 `li#prepare { break-after: auto; }`。

两个模板还用 `li:nth-last-of-type(2) { break-after: avoid; }` 尽量让同级列表的最后两项留在同一栏。`section > p:last-of-type` 选中本节最后一个直属段落，即使后面还有插图也能匹配。若要求段落是最后一个子节点，可用 `p:last-child`。两类选择器均支持 `first`、`last`、`only`、`nth` 和 `nth-last`。位置公式中，`2n + 1` 匹配奇数位，`-n + 2` 匹配计数方向上的前两位。位置以 XML 源顺序为准，后续参考文献排序不改变匹配结果。

## 引用源码行

用 `@import listings` 导入代码包。以 `:::code #mean [lines=2-6 start=100] Incremental average` 开头，以 `:::` 结束。两个选项均可省略。`lines` 选择单行或包含两端的行区间，从 1 开始计数，包含空行。`start` 指定**输入第一行**的显示行号。这个例子仅发布第 101 至 105 行。

用 `[#mean]` 引用代码清单，用 `[#mean:103]` 引用行号，用 `[更新步骤](#mean:103)` 自定义链接文字。行锚点 `ID:行号` 需保持唯一，总长不超过 96 个字符。自动折行只显示一次行号。参见[在线均值示例](listing-lines.md)。

在方括号内加上 `highlight=103` 或 `highlight=102-103,105` 即可突出指定的**显示行号**。区间不能重叠，也不能超出摘录范围。两套会议模板默认将这些行显示为蓝色。用 `code.highlight { color: #773311; }` 可同时改变原行和续行的颜色。

使用 `wide-` 开头的 ID，例如 `:::code #wide-merge 合并统计量`，可让代码清单横跨纸张双栏，结束后恢复分栏。两套模板会尽量将同一源码行的折行内容放在同一栏，并将标题与前两行、末尾两行分别保持在一起。超过整栏高度时允许拆分。参见[合并统计量](wide-listing.md)。

## 旋转插图与子图

用 `@import figures` 导入后，在 `@figure` 或 `@panels` 的图片行添加 `| rotate=90`。正数表示顺时针，可用角度为 0、±90、±180、±270。编译器先按原图像素坐标裁剪，再无插值旋转 RGB 像素，最后由排版引擎确定显示尺寸。图注始终保持正向。自定义解析器也可向 `node.image` 或 `node.panel` 的选项传入 `{rotate: -90}`。参见[扫描方向示例](rotated-panels.md)。

### 图注间距

在 `figure` 或 `panels` 上设置 `caption-gap`，控制图片与上方或下方图注之间的距离。该属性可继承，也可通过 `image#reverse { caption-gap: 2pt; }` 单独调整子图。支持相当于 0 至 256pt 的绝对长度。省略时取正文基础字号的一半并向下取整，外边距独立设置。用 [IEEE](ieee-captions.scss) 或 [ACM](acm-captions.scss) 样式编译 `rotated-panels.md`，对比纸张与窄屏的间距。使用此声明的存档需用支持该属性的阅读器打开。

要派生本地样式，在同目录的 SCSS 文件开头写 `@use "ieee";` 或 `@use "acm";`，再追加覆盖规则。每个文件支持一条开头的指令，依次查找同目录的 `_name.scss`、`_name.sass`、`name.scss`、`name.sass`。包含入口文件在内最多嵌套 16 个文件，循环引用会报错。此功能由 LibSass 编译前的预处理实现，仅支持上述子集。

### 多子图对比

可用 `panels { panel-columns: 2; panel-align: caption; }` 对比宽高比不同的图片。`panel-columns` 默认按宽度自动排列（`auto`），也可指定 1 至 4 列，最多不超过子图数。指定列数后请用媒体规则处理窄屏。`panel-align` 控制同一行内各子图整体的垂直位置，可取 `top`（默认）、`center`、`bottom` 或 `caption`。最后一种对齐图注首行，若对齐后行高超过可用栏高，则回退到顶部对齐。整组使用首张子图取得的布局设置，建议将两个属性写在 `panels` 上。含新声明的存档需要新版阅读器。

用 [IEEE](ieee-panels.scss) 或 [ACM](acm-panels.scss) 样式编译[三个观察窗口](panel-grid.md)，比较纸张通栏三列与窄屏单列效果。

### 按内容分配表格列宽

在 `@table` 中写 `widths: 6*,auto,auto`，第一列占六份权重，两个读数列各占一份。`auto` 会为表头和单元格中不可断开的单词和行内公式预留空间，简单数值列还会分别测量小数点两侧的最大宽度。空间不足时，弹性列按比例回收超出两倍字号下限的预留宽度，固定列宽不变。预估时采用公式的自然宽度。嵌入字体后，Unicode 文字使用字形排布后的宽度和允许的断行位置。空间不足时仍可换行或缩小公式。参见[公式列示例](formula-columns.md)。使用 `auto` 需要新版阅读器。参见[校准读数](auto-columns.md)。

### 科学计数法读数

在 `@table` 中把读数写在同一单元格内，例如 `-12.30(4)e-3`。符号、末尾零、括号内的不确定度和指数都按原文保留。空间足够时，同列的普通数值和科学计数法读数按尾数的小数点对齐，`7e-5` 的对齐点在 `e` 前。用 `auto` 为两侧预留宽度，单位建议写在表头。数据中出现非数值内容时，该列取消小数点对齐。参见[仪器读数示例](scientific-values.md)。

### 均值与误差

同列数据可写成 `12.3 ± 0.04` 或 `12.3 +/- 0.04`。使用 Unicode 符号时请通过 `--font` 指定含 ± 的字体。两种写法均保留原文。两侧都支持十进制数和科学计数法，误差项不带正负号。空间足够时按分隔符对齐。普通读数与带误差的读数请分列放置，以便各自对齐。参见[运行耗时示例](mean-error.md)。

### 表格行内留白

用 `table { table-row-padding: 2pt; }` 设置 Markdown 管道表格和 `@table` 的行内留白。该属性可继承，内容上、下各留出指定的距离，不改变列宽。支持相当于 0 至 72pt 的绝对长度。省略时每侧取单元格字号的三分之一并向下取整，最少 2pt。`@table` 可用 `table > thead` 设置重复表头，用 `table > tr` 设置数据行。Markdown 管道表格的所有行共用一个样式。参见[测量示例](row-spacing.md)及 [IEEE](ieee-rows.scss)、[ACM](acm-rows.scss) 样式。含此属性的存档需要新版阅读器。

### 响应式表格文字

在 `table` 上设置 `font-size` 和 `color` 可同时控制 Markdown 管道表格和 `@table`。后者还可通过 `table > thead` 和 `table > tr` 区分重复表头与数据行。自动列宽使用当前页面实际生效的字号计算。用 [IEEE](ieee-table-type.scss) 或 [ACM](acm-table-type.scss) 样式编译[校准读数](auto-columns.md)，窄屏下可见较小的字号和蓝色表头。含表格条件样式的存档请用新版阅读器打开。

### 给命令设置样式类

在可选的锚点之后、标题之前写一个类名，例如 `@table #results {.compact} Measurements`。可用 `table.compact { font-size: 7pt; }` 设置整个环境的样式。标题仍为 “Measurements”，引用仍用 `[#results]`。LaTeX 转换器会为局部 `\tabcolsep` 不超过 3pt 的表格添加这个类。

### 按内容分配列宽

在自动分列的 `@table` 开头写 `fit: natural`，可搭配 `width: 90%` 设置整表宽度。各列按正文中最宽单元格的宽度比例分配空间，表头允许换行，按最长单词预留宽度。字号仍由样式表控制。使用此选项时请省略 `widths:`。

### 分组表头

在可选的 `widths:` 之后、列名 `Batch | Mean | P95 | Mean | P95` 之前写 `groups: Input | Serial | > | Parallel | >`。每个 `>` 让左侧组名向右多占一列。分隔符与列数须和数据一致。两层表头在跨页时一起重复。可用 `table > thead` 设置两层表头，或用 `table > thead:first-of-type` 单独设置组名。`auto` 根据下层列名和数据计算列宽。图表读取下层列名，可用组名区分同名列。参见[耗时对比与柱状图](grouped-table.md)。分组表头需要新版阅读器。

### 用一张表对比两组数据

导入 `tables` 和 `charts`，在 `@bars` 或 `@line` 中写 `from #times: Batch -> Serial.P50, Parallel.P50`。两组数据共用纵轴，分别显示图例标记。列名重复时用 `组名.列名`，完全匹配的列名优先。单系列也能按组名取列。两列必须不同且为数值列。横轴按表中类别的顺序等距排列。折线图支持 2 至 12 个类别，柱状图支持 1 至 12 个类别。见[耗时对比](compare-series.md)。

JavaScript 解析器可调用 `readTableGroups(id)` 获取与数据列一一对应的只读组名数组。没有分组时返回 `undefined`。`readTable(id)` 的第一行仍为列名。

### 散点图

导入 `charts`，在 `@scatter` 下缩进书写 `x y` 坐标，每行一对。也可用 `from #samples: Time -> Probe A, Probe B` 从前面的表格取一组或两组数值。两轴均为线性坐标，所有系列共用坐标范围。横坐标可以重复。需要等距类别时使用 `@line`。建议在标题或图注里标明单位。每组支持 1 至 200 个点。若数据跨度相对偏移量太小，或刻度文字太宽，请换算单位或减去基准值。参见[不等间隔采样](scatter.md)。

在坐标对或 `from` 前的首个缩进行写 `scale: log-x`、`scale: log-y` 或 `scale: log-log`，分别让横轴、纵轴或双轴使用以 10 为底的对数刻度。对数轴上的所有值必须大于零，包括第二组数据。参见[索引性能示例](log-scatter.md)。

### 间断函数

导入 `plot` 后，在 `@plot` 内的 `tan(x)` 下一行写 `exclude: -pi/2, pi/2`。每个函数可以指定一组断点，最多 32 个，使用横轴范围内互不重复的常量表达式。绘图时跳过接触断点的采样区间，其他曲线不受影响。引擎会细分急弯，在仍有明显跳变时断开曲线。采样可能遗漏狭窄的细节，建议显式指定已知极点，并用 `y: -4..4` 限制纵轴范围，避免极点附近的较大有限值压缩其余曲线。参见[间断函数示例](discontinuities.md)。

### 四态时序图

导入 `sequence` 后，在 `@timing` 下为每个信号缩进写一行，例如 `Data: X101 ZZX0 1010`。`0` 和 `1` 表示低、高电平，`X` 用交叉线表示未知态，`Z` 用中线表示高阻态。也接受小写 x 和 z。空格和制表符只用于分组，不占时间槽。每张图支持 1 至 14 个不同名称的信号，每行需要相同数量的时间槽，范围为 1 至 16。参见[总线交接](bus-timing.md)。

### 嵌套调用时序图

导入 `sequence` 后，在 `@sequence` 下用 `Client => Server: fetch` 开始调用并绘制激活条。`return: response` 结束最近一层调用，自动用虚线回复调用方。只有当前被调用者可以发起嵌套调用。`Server => Server: parse` 这样的自调用会绘制错开的激活条。普通消息 `->` 和虚线回复 `-->` 不改变调用栈，也可以写 `Worker -> Worker: retry`。最多支持五个参与者，含返回语句共 14 行。参见[嵌套调用示例](nested-calls.md)。

### 甘特图里程碑

导入 `gantt` 后，在 `@gantt` 下每行写一项任务。可在首行写 `start 2025-12-30` 指定起点。依次写 `Analysis: 2d`、`Audit: 1d at 2025-12-30` 和 `Freeze: milestone after Analysis, Audit`，即可让两项任务并行，在最后一项完成时汇合。菱形表示不占工期的里程碑。显式写 `after` 会绘制依赖箭头。没有指定时间或依赖时，任务紧接上一行结束时间开始，不画箭头。工期按自然日计算，跨年时在日期上方标注年份。最多 14 项，跨度不超过 3660 天。参见[论文修订计划](release-plan.md)。

### 电压源与二极管

导入 `circuit` 后，在 `@circuit` 下写 `IN -- D1 Si -- OUT`，二极管阴极横线朝向第二个节点。写 `IN -- V1 5V -- GND` 时，电压源正极朝向第一个节点。在元件名前加 `reverse` 即可反接，主线和接地支路均适用。带编号的元件标识在整张图中应唯一。符号只表示连接关系和方向，不执行电路仿真。参见[电路极性示例](polarity.md)。

### 引用以数字结尾的标题

用 `[#third, #first, #second]` 引用 `## Trial 3 {#third}` 等标题时，按引用顺序保留每个标题的完整文字和链接。同一标识只出现一次。使用正文作为标签的 XML 锚点也遵循此规则。定理等自动编号的对象仍然可以合并为连续范围。参见[三组试验](title-links.md)。

### 续表标题

在 `@table` 正文第一行写 `continued: 续表  配对测量结果`，放在 `widths:` 和 `groups:` 之前。跨栏或跨页时，标题会在重复表头上方按栏宽换行。只接受纯文本，最多 256 个 UTF-8 字节。省略时仍显示 `(continued)`。原表标题保留引用锚点。已有文件仍可读取，使用新字段的表格需要新版阅读器。参见[配对测量示例](continued-table.md)。

### 横向合并数据单元格

在 `@table` 的数据行中，单独一个 `>` 会将左侧单元格向右扩展一列。例如先写 `Default | > | A`，下一行写 `^ | ^ | B`，即可合并成两列两行的矩形。向下延续时，矩形覆盖的每列都要写 `^`。换栏或换页时矩形保持完整。图表取数时，覆盖位置都能读到共享值。合并表头请用 `groups:`。参见[配对试验](merged-cells.md)。

### 分组线留白

在 `@table` 中，`table { table-rule-gap: 4pt; }` 会在每条 `---` 分组线及分组表头下方的分隔线上下各加 4 pt 留白。普通行与外框线的间距不变。默认值为零，接受 0 至 72 pt 的绝对长度。只调整数据行时可用 `table > tr`。分组线会避开纵向合并的单元格。参见[分组测量示例](rule-spacing.md)和 [IEEE](ieee-rules.scss)、[ACM](acm-rules.scss) 样式。使用该属性前请更新阅读器。

### 同行子图使用不同宽度

用 `panels > image#full { panel-weight: 2; }` 给总览图分配两倍于普通子图的空间。权重取 1 至 100 的整数，默认为 1。每行先扣除图间距，再按权重分配空间。图像的 `width=80%` 在分配后的位置内生效。单列时每张图独占一行。参见[采样窗口](panel-grid.md)与 [IEEE](ieee-weighted.scss)、[ACM](acm-weighted.scss) 样式。请使用新版阅读器打开带权重的子图。

### 检查嵌入字体的原生 PDF

安装 Python 和 PyMuPDF 后，可在仓库根目录运行以下可选检查。它会用 IEEE 和 ACM 两套模板生成论文与十二个示例的印刷版及窄屏版，检查嵌入字体、每页文本提取、内部跳转及分页索引渲染。请选择覆盖示例字符的字体。输出文件均为原生 PDF，像素比较仅用于测试。

```sh
python tests/portable_papers.py build/typiset examples NotoSerif.ttf NotoSerifItalic.ttf build/portable --reader build-reader/typiset
```

每页都必须有可见文字。安装 `pikepdf` 和 `pypdfium2` 后，在命令末尾加上 `--strict-pdf` 即可检查 PDF 结构警告和异常控制字符。PDFium 还会逐页比较索引单页与整篇对应页面的提取文本和渲染像素。

省略 `--reader` 时使用编译器程序导出。使用 Visual Studio 构建时，请在路径中补上配置目录和 `typiset.exe` 文件名。

### 从 PDF 复制数学公式

公式仍以矢量轮廓显示，选中复制时可取得编译后的 TeX 表达式，不含定界符和公式标签。跨行公式的完整表达式附在第一段，对齐公式按单元格分别提取。阅读器可能调整空格。[双向混排示例](bidi-math.md)按原文逻辑顺序将行内 TeX 写入整行替代文本。嵌入下列字体后，MuPDF 和 PDFium 从整篇和索引单页提取的文本在统一空白后相同。不读取 PDF `ActualText` 的阅读器仍可能复制出占位符。构建时用三个 `--font` 参数依次指定 Noto Serif、Noto Sans Hebrew 和 Noto Sans Arabic。旧文件请用新版编译器重新生成分页索引，并用配套阅读器导出。

### 在 BibTeX 中复用期刊名称

在同一文件内先定义再引用，名称不区分 ASCII 大小写。系统已预定义 `jan` 到 `dec` 的月份名。用 `#` 拼接字符串和数字，所需空格写在引号内。重复定义和前向引用会报错。每个值最多拼接 4096 段，每次导入的所有展开值合计不超过 16,777,216 个 UTF-16 代码单元。

```bibtex
@string{journalName = "The " # {Computer Journal}}
@article{knuth1984,
  author = {Knuth, Donald E.},
  title = {Literate Programming},
  journal = journalName,
  year = 1984
}
```

### 复用会议出版信息

同一文件中的 `@proceedings` 只提供共享信息，可以放在论文之前或之后。正文直接引用论文。每篇 `@inproceedings` 都可以覆盖会议名、年份、出版社、地址、卷、期、系列或月份。作者、页码、网址和 DOI 由单篇论文指定。不支持嵌套继承。

```bibtex
@proceedings{meeting, title={Annual Forum}, year=2023, publisher={Sample Press}}
@inproceedings{one, author={Doe, Jane}, title={First}, pages={5--7}, crossref={meeting}}
@inproceedings{two, author={Lee, Tao}, title={Second}, year=2024, crossref={meeting}}
```

### 引用学位论文

在示例目录内选择 IEEE 或 ACM 样式，使用 `--bib theses.bib` 编译[示例](theses.md)。[文献库](theses.bib) 展示了 `@phdthesis`、`@mastersthesis` 和 `@thesis`。请用 `school` 或 `institution` 填写学校。城市可用 `address` 或 `location` 指定。若需准确标注学位，可用 `type` 填写具体名称，例如 `M.A. thesis`。

### 引用文集章节

用 `--bib chapters.bib` 和任一会议样式编译 [chapters.md](chapters.md)。在[文献库](chapters.bib)中，用 `@incollection` 填写章节作者和标题。书名可直接写入 `booktitle`，也可用 `crossref` 引用同文件中的 `@book`。章节继承书名、编者、版次和出版信息。章号、页码和 DOI 各自填写。单章可以覆盖编者。只有编者的书也可以用自己的键单独引用。

### 让说明文字紧跟浮动表格

使用 `table#results { float: auto; break-after: avoid; }`，在空间允许时将表格和后面的说明放在一起。两者移至下一栏或下一页时，说明不会提前到表格之前填补空白。后文可以独立阅读时可省略 `break-after`。

## 用通用属性组合论文版式

在 SCSS 中直接声明版式。编译器不需要知道期刊或会议名称。下面的示例可保存为任意文件名，供 `--style` 加载。

```scss
@page print { size: 612pt 792pt; margin: 72pt; column-count: 1; font-size: 10pt; }
h1 { font-size: 16pt; margin-top: 20pt; margin-bottom: 18pt;
     typiset-rule-above: 2pt; typiset-rule-above-gap: 8pt;
     typiset-rule-below: 1pt; typiset-rule-below-gap: 6pt; }
author { typiset-author-columns: 3; typiset-author-min-width: 120pt; }
abstract { typiset-label: "内容提要"; typiset-label-display: block; }
abstract > field-label { font-size: 12pt; font-weight: bold; text-align: center;
                         margin-top: 18pt; margin-bottom: 6pt; }
keywords { typiset-label: "主题词："; }
h2 { typiset-number-suffix: period; }
h4 { typiset-run-in: auto; font-style: italic; }
```

- 作者区的栏数独立于正文。可指定 1 至 12 栏，当前宽度不足时按最小栏宽自动减少。若需合并署名并把单位移入脚注，在 `h1` 上设置 `typiset-affiliations: footnotes`。
- `typiset-label` 支持双引号字符串、`auto` 和 `none`。标签默认同行，设为 `block` 后可通过 `field-label` 单独设置字形、对齐和间距。
- `h1 { typiset-appendix-position: after-references; }` 将通过 `typiset-numbering: appendix` 标记的附录放到文献后。跨栏用 `column-span: all` 绑定到元素或章节 ID。
- 标签内容、标签位置、编号后缀、署名合并、附录位置和行内标题影响文档结构，须在媒体查询之外声明。作者栏数与标题横线可按设备宽度覆盖。
- 旧模板需把 `typiset-paper` 替换为对应示例中的独立声明。旧文件的编号保留用于解码，不再触发模板行为。要应用新版样式，请从源稿重新构建。
- 新建可用 `typiset init` 初始化的模板时，在 `examples/starters/` 添加 Markdown，在同一目录添加同名 SCSS，重新构建编译器即可。没有专用样式时使用 `examples/` 下的同名 SCSS。直接使用 `--style` 无需重新构建。
