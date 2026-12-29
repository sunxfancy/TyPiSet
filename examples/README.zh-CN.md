# TyPiSet 示例集

[English](README.md) · [项目首页](../README.zh-CN.md)

[IEEE 与 ACM 论文模板、起稿和匿名审稿](CONFERENCE.zh-CN.md)

第一次使用可从 01 开始。只看中文排版与字体可从 21 开始。每行的 Markdown 文件名（不带扩展名）也是单独运行的示例名。

## 生成示例

在仓库根目录使用 CMake 3.28 或更新版本。示例 01–20 无需下载额外字体。生成 21–27 前，先运行 `cmake -P tests/fonts.cmake`，或者用 `-DFONTS=路径` 指向包含相同字体的目录。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
cmake -DONLY=paper -P examples/render.cmake
cmake -P tests/fonts.cmake
cmake -P examples/render.cmake
```

脚本寻找 build/Release 或 build 下的 typiset。也可用 `-DCLI=路径` 指定可执行文件。默认输出到 `build-examples/`，可用 `-DOUT=路径` 修改。所有参数放在 `-P` 之前。每篇先编译一次，再从同一份 TYPS 导出 595×842 和表中窄屏尺寸两份 PDF。生成文件不纳入版本控制。

## 入门与页面

| # | 主题 | 源文件 | 配套文件 | 窄屏 |
|---|---|---|---|---|
| 01 | 参数化 Sass 与 JS 标题 | [paper.md](paper.md) | [paper.scss](paper.scss) · [paper.sass](paper.sass) · [_layout.scss](_layout.scss) · [build.js](build.js) | 320×600 |
| 02 | 双栏论文转单栏 | [article.md](article.md) | — | 320×600 |
| 03 | 行内公式、图片与表格 | [flow.md](flow.md) | [profile.png](profile.png) | 280×540 |


## 公式与学术引用

| # | 主题 | 源文件 | 配套文件 | 窄屏 |
|---|---|---|---|---|
| 04 | TeX 公式与 JS 接口 | [math.md](math.md) | [math.js](math.js) | 320×600 |
| 05 | 多行公式对齐 | [align.md](align.md) | — | 280×540 |
| 06 | 定理与证明 | [proofs.md](proofs.md) | — | 280×540 |
| 07 | 多目标交叉引用 | [refs.md](refs.md) | — | 280×540 |
| 08 | BibTeX 文献引用 | [citations.md](citations.md) | [references.bib](references.bib) | 280×540 |
| 09 | 作者年份引用与文内跳转 | [linked.md](linked.md) | [linked.scss](linked.scss) · [references.bib](references.bib) | 280×540 |


## 代码、表格与图示

| # | 主题 | 源文件 | 配套文件 | 窄屏 |
|---|---|---|---|---|
| 10 | 搜索算法伪代码 | [steps.md](steps.md) | — | 280×540 |
| 11 | 代码清单与行号 | [listings.md](listings.md) | — | 280×540 |
| 12 | 跨行表格与小数点对齐 | [grid.md](grid.md) | — | 280×540 |
| 13 | 组合图与题注 | [figures.md](figures.md) | — | 280×540 |
| 14 | 算法、表格、统计图与流程图 | [methods.md](methods.md) | [methods.scss](methods.scss) | 280×540 |
| 15 | 电路、时序、甘特图与函数图 | [engineering.md](engineering.md) | [engineering.scss](engineering.scss) | 280×540 |


## 科学写作与领域语言

| # | 主题 | 源文件 | 配套文件 | 窄屏 |
|---|---|---|---|---|
| 16 | 单位与不确定度 | [measurements.md](measurements.md) | — | 280×540 |
| 17 | 离子与电荷守恒 | [ions.md](ions.md) | — | 280×540 |
| 18 | 化学、单位与统计 | [lab.md](lab.md) | [lab.scss](lab.scss) | 280×540 |
| 19 | 整篇文档使用 DSL | [series.md](series.md) | — | 280×540 |
| 20 | 自定义 JS 解析器 | [domains.md](domains.md) | [stats.mjs](stats.mjs) · [domains.scss](domains.scss) | 280×540 |


## 字体与多语种排版

| # | 主题 | 源文件 | 配套文件 | 窄屏 |
|---|---|---|---|---|
| 21 | 中文禁则与双面装订 | [chinese.md](chinese.md) | [chinese.scss](chinese.scss) | 280×540 |
| 22 | 可变字重与真实斜体 | [faces.md](faces.md) | [faces.scss](faces.scss) | 300×640 |
| 23 | 按字形簇回退 | [fallback.md](fallback.md) | — | 300×640 |
| 24 | CFF1 字体轮廓 | [outlines.md](outlines.md) | [outlines.scss](outlines.scss) | 300×640 |
| 25 | 双向文字与数字 | [bidi.md](bidi.md) | — | 300×640 |
| 26 | 多语种塑形与全文提取 | [scripts.md](scripts.md) | [scripts.scss](scripts.scss) | 300×640 |
| 27 | 复制检索与逐字符核对 | [copy.md](copy.md) | — | 300×640 |

## 字体验收

- 22 比较同一句话的 400、700 字重和斜体。23 对照 e、ẹ、ẹ́ 的附标位置，24 结合样式表观察 CFF 字体轮廓。
- 25 检查括号和数字顺序。26 可用 PyMuPDF 1.26.7 和下方命令，提取所有带基准文件的渲染 PDF 并逐字符核对。27 可手工复制，检查重音、天城文连字和阿拉伯文句末标点。

```sh
python tests/pdf_extract.py --from-dir build-examples
```
