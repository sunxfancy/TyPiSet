# Tyπ · TyPiSet

[English](README.md) · [简体中文](README.zh-CN.md) · [文档](docs/README.zh-CN.md) · [Markdown](docs/MARKDOWN.zh-CN.md) · [逐包移植路线图](docs/ROADMAP.zh-CN.md) · [27 篇示例](examples/README.zh-CN.md)

**论文只编译一次。打印时沿用作者指定的版式，在小屏幕上按可用宽度重新排版。**

TyPiSet 是用 C++20 编写的文档编译器与排版引擎。`.typs` 文件保存阅读顺序、语义块和排版约束，阅读器提供页面尺寸。作者可以为期刊指定双栏版式，同时让其他尺寸自动重排。

**0.1.0 原型**由 [CI 配置](.github/workflows/ci.yml)在 Windows、macOS 和 Linux 上构建并测试。二进制格式仍可能调整。

构建入口见 [CMakeLists.txt](CMakeLists.txt)，[模块说明](cmake/README.zh-CN.md) 列出各项配置的维护位置。写作语法见 [TyPiSet Markdown](docs/MARKDOWN.zh-CN.md)，其余手册集中在 [docs](docs/README.zh-CN.md)。

## 监听修改并增量编译

```sh
typiset build paper.md paper.typs --watch
```

保存 Markdown 或命令行指定的样式、脚本、包、参考文献和字体文件时自动重编。编译失败会保留上次成功的输出，修正后自动重试。按 Ctrl+C 停止。间接引用的文件（如图片或 Sass 导入）不会单独触发构建。

仅修改独立单行正文时，监听进程可以直接更新文档树中的文本节点。支持以英文字母或常用汉字开头、仅含字母、汉字、数字、空格和部分标点的段落。结构、样式或带标记的内容变更会重新解析。使用脚本、外部包或复杂指令时也会完整解析。

日志中的 `reused_tree` 表示是否复用文档树，`reused_paragraphs` 和 `reused_formulas` 统计复用的不同文本和公式，`reused_frames` 统计复用的压缩数据块。文章按输出尺寸分别缓存段落测量和分页计划，所有尺寸共用 32 MiB 的排版缓存预算。`reused_measurements` 和 `reused_plans` 分别统计本次构建在所有尺寸复用的测量和分页计划总数。修改字体资源会清空排版缓存。每次仍会解析引用、生成页面并写出完整文件。退出后缓存释放。

日志中的 `compile_ms` 从读取构建输入计时至生成完整的 TYPS 数据，不含监听等待和写入输出文件的时间。运行 `python3 tests/watch_benchmark.py build/typiset` 可复测双尺寸文章的热编译和保存到输出的耗时中位数。脚本逐次核对增量和全量输出。

## CFF 字体与整簇回退

[字体样张](examples/outlines.md) 使用思源黑体 CN 和 Source Serif 4。第二个 e 带下加点，第三个同时带下加点和重音。思源黑体缺少下加点，排版器会将基字与附标一起交给 Source Serif 4。以下命令可在 Windows 包根目录运行。

```sh
typiset build examples/outlines.md outlines.typs --style examples/outlines.scss --font fonts/SourceHanSansCN-Regular.otf --font fonts/SourceSerif4-Regular.otf --font-italic fonts/SourceSerif4-It.otf
typiset export outlines.typs outlines.pdf --target 300x640 --format pdf
```

- 支持 OpenType 内的 CFF1 和可变 CFF2。编译器固定字重并提取子集，将三次曲线近似为 TrueType 二次曲线，保留字形编号、字宽与 OpenType 布局表。转换不保留原有提示指令。独立阅读器无需原字体。
- 对常见组合附标、连字序列、变体选择符、旗帜和 ZWJ 序列，按指定样式、常规字体的顺序优先寻找整簇覆盖。没有完整覆盖时再逐字符回退。重叠的常规字体映射使用 TYPS v13。分簇覆盖常见场景，尚未验证完整 Unicode 一致性，不保证彩色表情或所有变体字形。
- 使用 `cmake -P tests/fonts.cmake` 准备样例字体，将路径中的 `fonts/` 改为 `test-fonts/`。配置时添加 `-DTYPISET_CFF_FONTS=test-fonts` 可验证 CFF1、CFF2 和整簇回退。
- PDF 通过 ToUnicode 记录连字，通过 ActualText 记录双向行。使用 PyMuPDF 1.26.7 执行 `python tests/pdf_extract.py --from-dir build`，提取每份 PDF 并与 `tests/golden/<name>.txt` 比较。传入 `--update` 可重写这些基准文件。忽略 ActualText 的提取器（如本次测试的 pypdf）仍可能误排双向文字或输出多余字符。部分阅读器对整行逻辑文本的选区可能偏窄。

## 多语种塑形与双向排版

[多语种示例](examples/scripts.md) 使用 [Sass](examples/scripts.scss) 和六份 Noto 字体。Windows 包已包含这些字体。自行构建时可执行 `cmake -P tests/fonts.cmake` 下载并校验字体，随后将下方命令里的 `fonts/` 换成 `test-fonts/`。配置时传入 `-DTYPISET_SCRIPT_FONTS=test-fonts` 启用相关回归测试。

```sh
typiset build examples/scripts.md scripts.typs --style examples/scripts.scss --font fonts/NotoSerif.ttf --font fonts/NotoSerifSC.ttf --font fonts/NotoSansArabic.ttf --font fonts/NotoSansHebrew.ttf --font fonts/NotoSansDevanagari.ttf --font-italic fonts/NotoSerifItalic.ttf --font-bold fonts/NotoSerif.ttf --font-bold fonts/NotoSerifSC.ttf
typiset export scripts.typs scripts.pdf --target 300x640 --format pdf
```

- HarfBuzz 按字体、方向和文字系统执行 OpenType 字形替换和定位，断行时保持字形簇完整。SheenBidi 2.6 解析段落方向，排版器按行调整视觉顺序。公式作为单个对象参与排序。
- `--font-bold` 和 `--font-italic` 各自支持多次传入。请为静态字体选择对应字形。可变字体正文字重为 400，粗体为 700，斜体优先使用 ital 或 slnt 轴。样式字体缺字时回退到常规字体并模拟样式。带有专用样式字体的文档使用 TYPS v12。

## 中文论文与 Unicode 字体

在 [Markdown 示例](examples/chinese.md) 中用 `@article zh-CN` 切换摘要、关键词、定理、图表和交叉引用的默认标签。[Sass 示例](examples/chinese.scss) 通过 `color` 设置标题颜色，通过 `text-indent` 设置首行缩进（0 至 100pt）。`@page` 的 `gutter` 在奇数页左侧、偶数页右侧预留装订空间。中文相邻行合并时不额外插入空格。断行时考虑成对标点、句末避头、段尾孤字和中英间距。

```sh
typiset build examples/chinese.md chinese.typs --style examples/chinese.scss --font fonts/NotoSerifSC.ttf
typiset export chinese.typs paper.pdf --target 595x842 --format pdf
typiset export chinese.typs phone.pdf --target 280x540 --format pdf
```

Windows 分发包附带 [Noto Serif SC](https://github.com/google/fonts/tree/main/ofl/notoserifsc)，在包根目录执行上面的命令。自行构建时请把字体路径改成本地文件。可重复传入 `--font`，按顺序逐字符回退。未指定时，含中文的源文件优先使用 `TYPISET_FONT`，随后查找程序旁的 `fonts/NotoSerifSC.ttf` 和常见系统字体。配置 CMake 时传入 `-DTYPISET_TEST_FONT=/path/to/NotoSerifSC.ttf` 可启用中文集成测试。

编译器使用 HarfBuzz 10.4.0，将字形子集和字宽存入 TYPS v11。独立阅读器无需安装原字体即可重排并生成带 ToUnicode 映射的 PDF。请使用允许嵌入和子集化的 TrueType 或 OpenType CFF 字体。TTC 只读首个字体。数学公式仍按路径绘制。

## 用同一篇论文生成两种版式

在仓库根目录运行以下命令。需要 CMake 3.28 以上版本和支持 C++20 的 C/C++ 工具链。无需 Node.js、npm 或系统 TeX。首次配置会下载 [原生排版依赖](cmake/Dependencies.cmake)、 [QuickJS-NG](https://github.com/quickjs-ng/quickjs) 和 [ZeroErr](https://github.com/sunxfancy/zeroerr) 源码包，并校验 SHA-256。配置时传入 `-DBUILD_TESTING=OFF` 可跳过测试和 ZeroErr。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

把可执行文件所在目录加入 PATH，或将下方的 `typiset` 替换成单配置构建的 `./build/typiset` 或 Visual Studio 构建的 `.\build\Release\typiset.exe`。请使用新的输出路径，已有同名输出会被覆盖。

```sh
typiset build examples/paper.md paper.typs --script examples/build.js
typiset export paper.typs print.pdf --target 595x842 --format pdf
typiset export paper.typs mobile.pdf --target 320x600 --format pdf
```

导出完整 PDF 时，程序会在标准错误中报告正文排版警告，标明页码和坐标。`orphan` 表示段首一行独留在页底或栏底，`widow` 表示段尾一行独占页顶或栏顶，`runt` 表示多行段落的末行仅有一两个英文单词或不超过三个汉字。警告不影响导出。通过 `--page` 读取索引单页时跳过检查。

以下样式会在发出警告前尝试调整断行。`text-wrap: pretty` 按词数或字数避免短尾行。单独设置 `min-last-line` 时，仅按末行自然宽度占可用行宽的比例判断，取值为 0% 到 100%。同时设置时，两项条件都要满足。单行段落不受限制。找不到合适的断点时，同一末行只报告一次 `runt`，导出继续。

```css
p {
    orphans: 2;
    widows: 2;
    text-wrap: pretty;
    min-last-line: 20%;
}
```

[示例论文](examples/paper.md)首行为 `@page 595 842 42 2 10`。五个整数依次表示页宽、页高、四边统一页边距、栏数和正文字号。长度单位为磅（每英寸 72 磅），栏间距固定为 16 磅。

| 目标尺寸 | 命中规则 | 示例结果 |
| --- | --- | --- |
| 595 × 842 磅 | 精确匹配，页边距 42 磅，正文 10 磅 | 1 页双栏 |
| 320 × 600 磅 | 默认规则，页边距 26 磅，正文 12 磅 | 2 页单栏 |

宽高必须同时匹配。若作者没有另行指定，595 × 841 会使用默认规则。默认页边距取 36 磅、页宽的 1/12、页高的 1/12 三者中的最小值，向下取整。同一尺寸重复定义会报错。页面尺寸与输出格式独立选择，首个输出后端是 PDF。

## 用 Sass 编写参数化样式表

样式编译由进程内的 LibSass 完成。兼容层支持文件开头的一条本地 `@use`，可导入同目录的 `_name.scss` 或 `_name.sass`，用数值或 pt 覆盖默认参数，并调用带模块名前缀的混入。不支持完整的 Dart Sass 模块系统。

```sh
typiset build examples/paper.md styled.typs --style examples/paper.sass --script examples/build.js
typiset export styled.typs pocket.pdf --target 320x600 --format pdf
```

```sass
$unit: 2pt

@mixin profile($width, $height, $inset, $columns, $body)
  size: $width $height
  margin: $inset * $unit
  column-count: $columns
  font-size: $body * $unit

@page journal
  @include profile(595pt, 842pt, 21, 2, 5)

@page pocket
  @include profile(320pt, 600pt, 9, 1, 7)
```

[缩进式 Sass](examples/paper.sass) 和 [SCSS](examples/paper.scss) 通过 `@use` 引入[共享模块](examples/_layout.scss)，生成完全相同的二进制文件。基准单位为 2 磅时，窄屏版页边距为 18 磅、正文为 14 磅。将单位改成 3 磅并重新编译，两者就变为 27 磅和 21 磅。

LibSass 负责变量、运算、函数和混入。页面规则需要包含上述四项属性的完整 `@page` 规则。长度用整数磅，栏数用整数。名称是可选标签，实际按宽高选择配置。样式表会整体覆盖 Markdown 中尺寸相同的配置。同一来源重复定义尺寸或使用不支持的属性都会导致编译失败。暂不支持媒体查询。

只有计算后的数值会写入现有的 TYPS 配置表。阅读和导出不依赖 Node.js 或源样式表。

## 专业学术表达

```md
@import align
@import units
@import chemistry

@align #motion Motion
  #speed v(t) = v_0 + at
  #position x(t) &= x_0 + v_0 t + at^2/2

Integrate [#speed] to obtain [#position].

@proof By differentiation
  Differentiate the position with respect to time.

@algorithm #scan Scan
  for item in items
    #visit inspect(item)

See [#visit].

@measure 12.340(15) V
@measure 1.234(5)e-3 A
@reaction Cu^2+(aq) + 2e^- ->[cathode] Cu(s)
```

```sh
typiset build examples/align.md align.typs
typiset export align.typs align.pdf --target 280x540 --format pdf
```

[对齐公式](examples/align.md) · [证明](examples/proofs.md) · [伪代码](examples/steps.md) · [计量](examples/measurements.md) · [离子](examples/ions.md)

- @align 每行直接写一个数学表达式，无需美元符。默认按第一个顶层等号对齐，也可显式写一个 & 指定对齐点。跨组连续编号，和原有独立公式标签分开计数。行首加 #id 即可引用。窄栏允许在右式的数学边界换行，编号保留在最后一行。对齐公式使用 TYPS v10，需要新版阅读器。
- 证明支持标题、多段正文与独立公式。最后一段或末尾公式会自动追加空心方框，已有结束标记时不重复添加。定理、引理、命题和推论默认按节共享编号。
- 在算法的执行步骤前写 #id，正文用 [#id] 引用。嵌套行显示引导线，注释和输入不占行号，分页后继续编号。
- @measure 支持末位误差、两项括号误差或显式 +/-，沿用现有单位语法。12.340(15) V 表示 12.340 ± 0.015 V，1.2(3)(4) V 表示两项不确定度。括号后的指数作用于整个测量值，显示时保留尾零。包含小数的纯数值表格列在宽度允许时自动对齐小数点。混合列保持原有对齐方式。
- 电荷写在化学式之后、物态之前，例如 ^+、^2- 或 e^-。同位素写在元素之前，例如 ^14C 或 ^227_90Th。结晶水用 * 或 . 连接，例如 CuSO4*5H2O。可在 -> 或 <-> 后用方括号标注简短 ASCII 条件。编译器检查原子和净电荷守恒，不自动求配平系数，也不判断反应能否发生。

## 插图、组合子图与长表

```md
@import figures
@import tables

@figure #peak Center
  profile.png | crop=210,0,420,248 | width=70% | caption=top

@panels #profiles Two views
  profile.png | #left Rising edge | crop=0,0,420,248
  profile.png | #right Falling edge | crop=420,0,420,248

Compare [#left] and [#right].

@table #runs Run time
  widths: 80, *, 2*
  Worker | Batch | Time (ms)
  A      | 8     | 4.2
  ^      | 16    | 7.1
  ---
  B      | 8     | 3.9
```

```sh
typiset build examples/figures.md figures.typs
typiset export figures.typs figures.pdf --target 280x540 --format pdf
typiset build examples/grid.md grid.typs
typiset export grid.typs grid.pdf --target 595x842 --format pdf
```

[插图示例](examples/figures.md) · [原图](examples/profile.png) · [72 行长表](examples/grid.md)

- 图像路径相对于文稿。编译时解码 JPEG 或 PNG，裁剪参数依次为从左上角起算的 x、y、宽、高，单位为源像素。只保存裁剪后的 RGB 数据。裁剪前的源图也须符合 8 MiB 解码预算。宽度可设为可用区域的 1% 至 100%，按原比例缩放，另受页面高度限制。题注默认放在下方，可逐图指定 top 或 bottom。
- 组合图含 2 至 4 个子图，每个子图需要唯一 ID 和题注。整组与子图均可独立跳转。并排时每格约需 15 个正文字号的宽度，窄栏自动堆叠，允许在子图行之间分页。图和自己的题注保持在一起，按原文顺序排版。
- 可选的 widths 行接受整数磅和弹性权重。扣除固定宽度后，* 与 2* 按 1 比 2 分配剩余空间。单独一行 --- 绘制分组线。仅含 ^ 的单元格与上方数据格合并，分组线自动绕开该列。图表取数会展开合并值。合并组及其表头必须能放入一栏。tables 包的表格跨栏、跨页时重复表头并标记 (continued)。普通 Markdown 表格沿用原有布局。
- 包生成的插图，以及带有宽度、分组线或合并单元格的表格使用 TYPS v9。新版阅读器保留对旧格式的读取支持。

## 可跳转的引用与文献管理

```sh
typiset build examples/linked.md linked.typs --bib examples/references.bib --style examples/linked.scss
typiset export linked.typs linked.pdf --target 595x842 --format pdf
```

```md
@article
@cite-style author-year
# Notes
## Introduction {#intro}
[+@knuth1984] discusses literate programming. See [#a, #b, #c].

@theorem #a
  First claim.
@theorem #b
  Second claim.
@theorem #c
  Third claim.

Return to [#intro] or consult [@knuth1984].
```

[综合案例](examples/linked.md) · [分组引用](examples/refs.md) · [BibTeX 数据](examples/references.bib)

- 章节 ID 和包锚点可作为 PDF 内部跳转目标。TYPS v8 保存引用区间和目标，重排后为跨行引用逐行生成链接区域。可继续读取旧版文件，v8 需要新版阅读器。
- 组合引用按类型分组、去重并按编号排序。同一前缀下连续三项以上合并成范围，两端分别可点击。复数和连接词采用英文规则。
- 论文模式可重复使用 `--bib` 导入多份文件。支持 UTF-8 的 article、book、inproceedings、misc、software、dataset、online、techreport 和 unpublished 条目。请提供 title、author（或 organization）和四位 year（或 ISO 格式 date）。参见[软件和数据引用](examples/CONFERENCE.zh-CN.md#bibtex-软件和数据)。仅列出实际引用的条目，按首次引用排序。文献键为 1 至 92 个 ASCII 字母、数字或下划线、点、冒号、短横线。请为自动生成的链接保留 bib: 前缀。作者年份标签相同时按首次引用顺序自动添加 a、b 等后缀。暂不展开 TeX 宏。
- 默认采用数字引用。正文使用作者年份制时，在 `@article` 紧接的下一行写 `@cite-style author-year`。用 `[@key]` 得到 (Knuth, 1984)，用 `[+@key]` 得到 Knuth (1984)。作者年份制需要结构化文献记录。可用 `ref[target="knuth1984"]` 等选择器调整样式。

## 工程图与代码清单

```md
@import circuit
@import sequence
@import gantt
@import plot
@import listings

@circuit RC
  Vin -- R1 10k -- Vout
  Vout -- C1 100nF -- GND

@sequence Read
  Client -> API: request
  API --> Client: result

@timing Signals
  CLK: 0101 0101
  EN:  0011 1100

@gantt Plan
  start 2026-05-04
  Design: 2d
  Board: 5d
  Firmware: 4d after Design
  Test: 3d after Board, Firmware

@plot Response
  x: -pi..pi
  y: -1..1
  sin(x)
  cos(x)

:::code Literal text
  print("<node>$1</node>")
:::
```

```sh
typiset build examples/engineering.md engineering.typs --style examples/engineering.scss
typiset export engineering.typs engineering.pdf --target 595x842 --format pdf
```

[工程图示例](examples/engineering.md) · [代码清单示例](examples/listings.md)

- 电路首行写命名节点与 R、C、L 元件交替的主线，其余行可从已命名节点引出接地支路。最多五个位置。元件值用于标注，不进行电路仿真。
- 交互时序用 -> 表示请求，--> 表示返回，支持 2 至 5 个参与者、最多 14 条消息。数字波形最多 14 路，每路 1 至 16 个等长二值时隙，可用空格分组。
- 甘特图最多 14 个任务，总跨度最多 3660 个自然日。不指定 start 时从 D1 计数。默认接续上一任务。after 后用逗号分隔前置任务，也可在指定项目起始日后用 at YYYY-MM-DD 固定开始日期。条形终点为结束后的首日，日历刻度显示月和日。
- 函数图支持一至两条表达式或单行 `@plot sin(x)`。默认横轴为 −5 到 5，纵轴自动适配。乘号须显式写出。支持 ^、括号、pi、e、sin、cos、tan、sqrt、abs、exp、log（自然对数）和 log10。固定 192 个采样区间可能遗漏狭窄特征或间断点。有极点时建议指定纵轴范围。
- 代码清单使用 TYPS v7，等宽字、行号、自动折行，制表符展开为四个空格。顶格单独一行 ::: 结束代码块。尚无语法高亮。其余新绘图复用 v6。

## 算法、表格、统计图和流程图

```md
@import algorithms
@import tables
@import charts
@import flow

@algorithm #best Select
  in: runs
  for run in runs
    if run.time <= 15
      keep(run)

@table #runs Results
  Batch | Time (ms) | Items/s
  8     | 5         | 1600
  16    | 8         | 2000
  32    | 12        | 2667

@bars Throughput
  from #runs: Batch -> Items/s

@line Latency
  from #runs: Batch -> Time (ms)

@flow Screening
  Measure -> In budget?
  In budget? -> Yes: Keep -> Done
  In budget? -> No: Skip -> Done
```

```sh
typiset build examples/methods.md methods.typs --style examples/methods.scss
typiset export methods.typs methods.pdf --target 595x842 --format pdf
```

[论文示例](examples/methods.md) · [样式表](examples/methods.scss)

- **algorithms** 默认启用。每级缩进两空格，最多八级。输入输出可省略。以 // 开头的行作为不编号的注释。旧式短横线写法仍然可用。伪代码只排版，不执行。
- **tables** 首行为表头，支持竖线、制表符或简单逗号分隔，不解析带引号的 CSV。支持 2 至 16 列。首列之后的简单文本单元格右对齐。可跨页，单行不拆分，续页重复表头。支持行内公式。用 `table > thead` 和 `table > tr` 设置表头和正文的字号。
- **charts** 单系列分类图支持每行一个 `Small: 12`，也可直接读取同一文档前面表格的两列，列名须精确匹配。按输入顺序等距排列，最多 12 个点，折线至少两个点。支持负数和包含零的自动刻度。柱状图和折线图共享编号。
- **flow** 用箭头描述路径，同名节点自动合并，问号结尾生成判断菱形。箭头后用冒号分隔分支名与节点。支持最多 10 层、每层 4 个节点、48 条边的有向无环图。连线需连接相邻层。建议使用短标签，密集图可能出现交叉。
- **阅读器** 使用 TYPS v6 保存包生成的表格和绘图，仍可读取旧文件。每张图整体分页，包含矢量图形和可选中文字。标签过长时可能无法适应窄页。自定义解析器可返回 `node.row(cells, header)` 和 `node.drawing(width, height, primitives)`，参见 [charts.mjs](packages/charts.mjs) 与 [flow.mjs](packages/flow.mjs)。

## 导入领域语言

[实验报告](examples/lab.md) · [样式](examples/lab.scss) · [整份文件示例](examples/series.md)

导入放在所有内容之前，包括 `@article`。普通导入可使用包名限定的命令及无冲突的短命令。设置别名后仅通过别名调用。导入只影响当前编译，重复导入和命名空间冲突会报错。编译器先登记包名，文档导入时再加载对应模块。academic 和 algorithms 仍默认启用。

```md
@import chemistry as chem
@import units
@import statistics

@chem.reaction 2H2 + O2 -> 2H2O

@convert 72 km/h -> m/s

@summary #sample Readings
  18, 20, 19
  21, 22

:::summary #repeat Second run
21 20 18
20 19
:::
```

```sh
typiset build examples/lab.md lab.typs --style examples/lab.scss
typiset export lab.typs lab.pdf --target 595x842 --format pdf
typiset build examples/series.md series.typs
```

主解析器决定边界，每次只向包传递一次调用。输入的 form 字段与编号的 scope 分开。

| form | 输入范围 |
|---|---|
| line | 命令后的参数作为 title，正文为空。 |
| indent | 紧接的下一行缩进两空格或一个制表符即开始正文。去掉一级缩进，允许内部空行，退回原缩进时结束。 |
| fence | 行首 `:::命令` 开始，单独一行的顶格 `:::` 结束。保留缩进，不能嵌套。 |
| document | 导入后直接写 `@document summary`，余下文件一次性交给解析器。命令必须声明 `document: true`。 |

正文按文本传入，不递归执行其中的命令。返回的节点继续参与样式匹配和引用解析。普通段落不会隐式切换语言。

- [chemistry](packages/chemistry.mjs) 检查中性反应式的原子守恒，支持整数系数、括号、物态 (s)、(l)、(g)、(aq) 和箭头 ->、<->。离子写法见专业学术表达，暂不自动配平。
- [units](packages/units.mjs) 对支持的单位按从左到右的乘除顺序换算，幂可写 m3 或 m^3。前缀支持 G、M、k、c、m、u、n。暂不支持有偏移量的单位，最多显示 12 位有效数字。
- [statistics](packages/statistics.mjs) 接受 2 至 100000 个逗号或空白分隔的数字，输出均值、样本标准差（分母 n−1）、中位数和范围，保留至多六位有效数字。反应式和单位换算在块内每行一条。

要添加自己的语言，将以下可信 ES 模块保存为 notes.mjs，构建时传入 `--package notes.mjs`。文档开头写 `@import notes`，即可使用 `@note Hello`。包名取自文件名。导入只查找已注册的名称，不从 Markdown 指定的路径读取或执行代码。`--package` 只登记名称，模块在 `@import` 之后才执行。包还可以导出 `styles` 对象来注册样式回调。文档用语集中在 [i18n.mjs](packages/i18n.mjs)；自定义包可以 `import {heading, t} from 'typiset:/packages/i18n.mjs'`，并从解析器输入读取 `locale`。`--script` 仍是普通脚本，可以继续调用 `typiset.package` 直接注册命令。

```js
export default {
  note: {
    document: true,
    parse({form, title, body}, node) {
      const text = form === 'line' ? title : body;
      return text.trim().split(/\r?\n/).filter(s => s.trim()).map(s => node.text(s.trim()));
    }
  }
};
```

## 文档元素与学术扩展包

Markdown、内嵌 XML 元素和包输出在编译期共用一棵以 `document` 为根的元素树。公式内使用 TeX 数学语法，正文使用原生命令。[论文示例](examples/domains.md) · [样式表](examples/domains.scss) · [解析器与样式回调](examples/stats.mjs)

```md
## Method {#method}
See [#bound].

@theorem #bound Mean bound
  The mean is at most $M$.

Second paragraph.

<note class="practical" ref="units">
Use milliseconds.
</note>
```

```scss
section:nth-of-type(1) > p:nth-of-type(2) { font-style: italic; }
#method > h2 { font-size: 16pt; }
theorem[ref="bound"] > heading { font-size: 14pt; }
ref[target="bound"] { font-weight: bold; }
note.practical { typiset-js: callout; }
```

```sh
typiset build examples/domains.md domains.typs --package examples/stats.mjs --style examples/domains.scss
typiset export domains.typs domains.pdf --target 595x842 --format pdf
```

单个井号生成 h1，两个井号开启包含 h2 的 section，更深标题生成嵌套 subsection。空行分段。示例只计第一节直属的 p，跳过标题与定理。nth-child 则计算所有同级元素。两者均支持正整数、odd 与 even。可用标签、类、ID、属性存在或相等、子代、后代与逗号列表。按选择器优先级及源码顺序应用规则，字形、字号和左缩进传给后代。

- 用 `#bound` 或 `theorem[ref="bound"]` 定位目标，用 `ref[target="bound"]` 选中 `[#bound]` 或 `<ref target="bound"/>` 生成的引用文字。对于 `[@paper]`，正文引用用 `ref[target="paper"]`，文末条目用 `reference[ref="paper"]`。
- 目前实现 XML 子集。容器的起止标签各占一行，属性值加引号。独占一行的成对标签视为块，句内支持一层成对标签。块文本支持整数磅的 font-size（6–72pt）和 margin-left（0–256pt，最多栏宽三分之一）。行内和块文本均支持 font-weight（normal 或 bold）与 font-style（normal 或 italic），同一处只用一种字形。表格和图片保留专用布局。暂不支持完整 XML、浏览器 CSS 或通用 LaTeX 导入。
- 包的 `styles` 导出，或脚本中的 `typiset.style('callout', fn)`，注册同步回调，接收 tag、attrs、index、ordinal 和 text，返回属性对象。包样式在文档导入该包时注册。样式只指定回调名。仅加载可信包和样式表。
- 内置 theorem、lemma、proposition、corollary、definition、example、assumption、proof、remark 和 algorithm。前四种默认按节共享编号。命令前可写 `@set theorem label=Result scope=document`，另可设置 counter（名称或 false）、style（text 或 emphasis）。正文缩进两空格。算法使用可选的输入输出字段和缩进伪代码。
- 可重复使用 `--package` 加载 `.mjs` 解析模块。默认导出命令表，例如 `export default {sample: {parse(input, node) { return [node.text(input.body)] }}}`。输入包含 title、body、line、config、number、reference 和 anchor。同步返回由 text、heading、emphasis、step 或 equation 节点组成的非空数组。先导入该包，再用 `@stats.sample` 或无歧义的简称。`--script` 可调用 `typiset.configure`，最终须返回 Markdown 字符串。
- TYPS v5 在 v4 块文本后增加命令、锚点、节点类型、缩进、字号、字形、左边距和行内字形区间。未使用组件及元素样式的文档沿用旧格式。阅读器无需执行 JS 或匹配选择器。

## 期刊论文

```sh
typiset build examples/article.md article.typs
typiset export article.typs article.pdf --target 595x842 --format pdf
typiset export article.typs mobile.pdf --target 320x600 --format pdf
```

首个非空行写 `@article`，完整用法见[示例论文](examples/article.md)。唯一的一级标题 `#` 后可用 `@author`、`@affiliation`、`@abstract`、`@keywords` 分行指定作者、单位、摘要和关键词。这些字段均跨栏。用 `##`、`###` 等标题生成章节编号，不可跳级。正文以 `[@key]` 引用，文末每行用 `@ref key 文献内容` 定义一条文献。文献按首次引用顺序编号，引用未定义或重复定义会报错。

论文模式按 Times 比例字体测量字宽，在词距允许时两端对齐。排版时优先保持标题与正文相邻、避免段落首尾单行落在不同栏，并平衡末页栏高、添加页码。纯文字论文写入 TYPS v2，在每个语义块级别后增加一个角色整数。普通文档仍写入 v1，新版阅读端兼容两者。本示例采用 ASCII 和手工编排的文献条目。

## TeX 数学公式与 JavaScript 接口

[Markdown 源稿](examples/math.md) · [QuickJS 示例](examples/math.js) · [C++ 接口](include/typiset/typiset.hpp)

数学排版直接调用 C++ MicroTeX，使用 stb_truetype 从内嵌字体中读取矢量轮廓。支持 MicroTeX 的公式子集，与 MathJax 的命令覆盖和字形度量可能不同。

```sh
typiset build examples/math.md math.typs --script examples/math.js
typiset export math.typs paper.pdf --target 595x842 --format pdf
typiset export math.typs phone.pdf --target 320x600 --format pdf
```

```js
// QuickJS (build.js)
const { inline, display, ref, render } = typiset.math;
const tex = String.raw`\frac{a+b}{2}`;
const preview = render(tex, { display: true });
markdown + "\n\nFor " + inline("a,b>0") + ", see " + ref("mean") +
  display(tex, { label: "mean" });
```

```cpp
#include <typiset/typiset.hpp>
auto result = typiset::render_math(R"(\sqrt{x^2+1})", true);
auto svg = result.svg;
auto width = result.formula.width / 1000.0;
```

行内公式用 `$...$` 或 `\(...\)`。独立公式另起一行，以 `$$` 或 `\[` 开始，用 `$$` 或 `\]` 结束，可以跨多行。在公式内写 `\label{key}` 即可编号，正文用 `\eqref{key}` 引用，允许先引用后定义。无标签公式不编号。

QuickJS 的行内、独立公式及引用函数返回 Markdown 片段。`typiset.math.render()` 同步调用下方的 C++ 接口，返回 SVG、矢量路径和以 em 为单位的宽度与基线上下高度。C++ 中的尺寸单位为千分之一 em。每篇文档缓存相同公式。

[内置的 MicroTeX 核心](third_party/microtex/README.zh-CN.md)在编译时测量公式，区分一元符号后，标记顶层关系符和二元运算符的位置。文档同时保存断点和对应的完整矢量路径边界。窄屏阅读时按栏宽选择断点，只在末行标注一次编号，过宽且不可拆分的片段才缩放。行内公式、分式和矩阵保持整体。PDF 中的公式为矢量图形，文本提取不包含公式。暂不支持完整 LaTeX 文档和任意宏包。

## 公式、表格与插图重排

```sh
typiset build examples/flow.md flow.typs
typiset export flow.typs print.pdf --target 595x842 --format pdf
typiset export flow.typs phone.pdf --target 280x540 --format pdf
```

[示例论文](examples/flow.md)包含一个多项式、一幅内嵌曲线图和表头带公式的表格。页面宽度为 595 磅时公式占一行，280 磅时分成两行。编译后即使移走原始 PNG 也能阅读。

- 表格每行首尾都需要竖线，分隔行每格至少三个短横线，支持 2 至 16 列。单元格内可换行，每一整行必须能放进单页。不支持合并单元格及单元格内的字面竖线。
- 插图单独一行写作 `![Caption](profile.png)`。PNG 和 JPEG 文件须位于 Markdown 所在目录或其子目录。C++ 调用时用 `compile` 第四个参数传入资源根目录。透明背景按白色合成，图片等比缩放，与自动编号图注一起分页。每份文档的未压缩 RGB 数据总量上限为 8 MiB，文件总大小上限为 16 MiB。
- [排版基础组件](src/boxes.hpp)以千分之一磅测量排版单元和弹性间距。水平盒排列文字和公式片段，垂直盒对各行分页，表格行和带图注的图片作为复合单元处理。v1 的 Courier 路径保留原等宽断行规则。

### 独立阅读端

```sh
cmake -S . -B build-reader -DTYPISET_READER_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-reader --config Release --parallel 4
```

只构建 `typiset_engine` 和仅支持导出的命令行程序，首次配置下载 HarfBuzz 和 SheenBidi，构建完成后可离线运行。完整编译器还会编译 [内置的 MicroTeX 源码](third_party/microtex/README.zh-CN.md) 处理数学公式。阅读端不解析 TeX，也不执行脚本。完整版首次配置时仍会下载其他已锁定版本的依赖。

## 架构

### 1. 解析与编译 · `typiset_compiler`

[编译器](src/compiler.cpp)将 Markdown 文件读入内存。可选的[构建脚本](examples/build.js)通过全局字符串 `markdown` 读取源文档，脚本求值结果必须为字符串。只运行可信脚本。QuickJS-NG 仅由编译端链接。编译器识别标题和段落、合并段内软换行、检查页面几何约束，再序列化结果。文件中不包含脚本或字节码。

[编解码器](src/format.cpp)依次写入四字节魔数 `TYPS`、版本号、配置数量与配置表、语义块数量与语义块序列。每项配置包含指令中的五个字段。每个语义块保存标题级别（0 表示段落）、文本字节数和文本。整数均为小端无符号 32 位。解码器会拒绝未知版本、非法计数、截断数据和多余尾部字节。

### 2. 约束求解、排版与渲染 · `typiset_engine`

[排版引擎](src/layout.cpp)选择目标配置，计算断行，依阅读顺序填充各栏，生成带页面坐标的文本行。[PDF 后端](src/pdf.cpp)据此写出页面。阅读器可以单独链接引擎，在窗口变化时复用已解码的文档。也可以通过[公开接口](include/typiset/typiset.hpp)直接导出。

```cpp
#include <typiset/typiset.hpp>

auto render(const std::string& bytes, typiset::Target target) {
    auto document = typiset::decode(bytes);
    return typiset::pdf(typiset::layout(document, target));
}
```

v1、v2、v3 分别支持基础文本、论文语义和公式轮廓。存在公式断点、表格或图片时编译器写入 v4。v4 在版本号后存储论文标志，每块都有角色字段。图片存储宽高和 RGB 字节。每条公式附加断点数和断点列表，每项记录横坐标、路径字节偏移和断行代价。旧文件可直接读取，旧版阅读器无法读取 v4。

## 版面复现与性能

写作预览与导出应共用同一排版函数。[测试](tests/pipeline.cpp)覆盖目标匹配、分栏变化、同一构建下重复导出的 PDF 字节一致性、脚本剥离和异常输入。精确配置可以固定页面几何参数。若要跨版本、跨平台复现论文版面，还需要嵌入字体、固定文字塑形规则版本，并对照参考版面做回归测试。

当前每次调用都会重新排完整篇文档。实时缩放是设计目标。下一步将缓存段落测量结果，只重新计算受影响的页面，并用长篇论文测量窗口缩放时的延迟。

## 能力范围

- **已实现**　单文件 [TyPiSet Markdown](docs/MARKDOWN.zh-CN.md)：宿主标题、段落、公式、表格、插图和 XML，以及 JS 包命令。UTF-8、嵌入式 TrueType 子集、Courier 和 Times 字体、1 至 4 栏、宽高各 120 至 20,000 磅。过长单词按字符切分。CommonMark 的强调、列表和链接按原文显示。
- **下一阶段**　多文件工程、资源压缩、彩色字体和更多阅读器验证。
- **论文出版**　浮动插图、可配置分页约束、交互式阅读器以及 HTML 和 EPUB 输出。

## 许可与品牌

项目自有代码及文档采用 [MPL-2.0](LICENSE)，见[源码声明](NOTICE)。允许商业使用和集成到闭源产品。对外分发可执行文件时，请向接收者提供对应的 MPL 覆盖部分源码（含修改），并说明获取方式。不含 MPL 代码的独立文件可采用其他许可。

自有[示例与模板](examples/LICENSE)采用 MIT。再分发副本或实质性部分时，请保留 MIT 声明。初始化项目时会生成 `LICENSE.template`。使用 TyPiSet 撰写论文不会给作者的原创内容指定许可证，也无须展示标志。字体及其他素材请另行核对授权。

另见[品牌政策](TRADEMARKS.zh-CN.md)及[第三方声明](THIRD_PARTY_NOTICES.zh-CN.md)。
