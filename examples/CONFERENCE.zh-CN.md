# 会议论文模板

[English](CONFERENCE.md) · [全部示例](README.zh-CN.md)

这两篇示例用于撰稿和检查版面。正式投稿时请遵照具体会议的最新要求。作者、单位和数据均为示例。

| 模板 | 论文 | 重点检查 |
|---|---|---|
| [IEEE 会议](ieee.scss) | [传感器缓冲区容量设计](ieee.md) | 公式编号、证明中的交叉引用、算法、共用数据的表格与图表 |
| [ACM sigconf](acm.scss) | [小尺寸图表中的窄峰保留](acm.md) | CCS 和引文信息、Python 代码、裁剪子图、公式和结果表格 |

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

1. 在 `@article` 前导入领域包。全文只写一个标题，随后依次写作者、单位、摘要和关键词。替换联系方式，需要时可以多次使用单位字段。
2. 编辑时保持标识符稳定。用 `{#method}` 定义章节标识，用 `[#sizes]` 引用领域包对象。示例中的文献按首次引用顺序编号。使用 BibTeX 可参考[引文示例](citations.md)。
3. 在样式文件开头的 `@use` 中调整正文字号、Letter 页边距、标题字号和首行缩进。页面配置位于共享样式中。请避免在稿件中重复声明相同尺寸的 `@page`。
4. ACM 稿件应从 [ACM 计算分类系统](https://www.acm.org/publications/class-2012)选择分类词并写入 `concepts` 元素，再将主办方提供的出版信息填入 `publication`。匿名审稿前请检查署名和自引信息块。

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
