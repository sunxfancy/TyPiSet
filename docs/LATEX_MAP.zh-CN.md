# LaTeX 常用包功能对照

[English](LATEX_MAP.md) · [路线图](ROADMAP.zh-CN.md) · [Markdown](MARKDOWN.zh-CN.md)

路线图按论文复用价值列出了对应的 LaTeX 包，但没有写明准备引入哪些功能。本文根据各包的用户手册整理常用能力，对照 TyPiSet 现状，并给出本系统采用的文法和命令。数学公式继续使用已支持的 TeX 子集。其余能力使用 TyPiSet 的 DSL、行内写法和 Sass，不引入 LaTeX 宏包本身。

手册来源为 CTAN 或 texdoc 上的当前用户文档，包括 circuitikz 1.8.7、pgf-umlsd 0.7、tikz-timing 0.7f、pgfgantt 5.0a、pgfplots 1.18.3、listings 1.11b、hyperref 7.01u、cleveref 0.21.4、biblatex 3.23、natbib 8.31b、graphicx 指南、caption 3.6、subcaption、booktabs 1.61803398、tabularx 2.12a、longtable 4.28、multirow、amsmath 用户指南、amsthm 2.20.3、algorithm2e、siunitx 3.6.8、mhchem 4.10、geometry 6.3a、xcolor 3.02、babel 26.17 和 microtype 3.2d。

## 取舍原则

- 论文里反复出现、并且能落成稳定语义的功能优先移植。
- 依赖任意 TikZ 坐标、宏展开或导言区编程的功能不移植。
- 命令写成 `@command`、围栏或短行内形式，由领域包解析正文。
- 阅读器只看到展开后的节点，不执行 JavaScript。

## 1. 工程图和代码

| 包 | 手册中的常用功能 | TyPiSet 现状 | 本系统文法 |
|---|---|---|---|
| circuitikz | 电阻、电容、电感、电源、二极管、电流源、开关、节点、电压电流标注、晶体管和逻辑门 | 已有 R、C、L、电压源、二极管、极性和节点。本轮加入电流源和开关 | `@circuit` 正文：`Vin -- I1 2A -- Vout`，开关写 `S1 open` 或 `S1 closed`。`reverse` 可用于 V、I、D |
| pgf-umlsd | 参与者、同步调用、返回、自调用、嵌套调用、opt/alt/loop 片段、延迟消息 | 已有请求、返回、自调用、激活条和嵌套调用。本轮加入 opt、alt、loop | `opt 标签`、`alt 标签`、`else 标签`、`loop 标签`，以单独一行 `end` 结束 |
| tikz-timing | H/L/Z/X、时钟 C、数据单元 D{}、总线、重复和行内节点 | 已有等长 0/1/X/Z。本轮加入时钟和带标签的数据单元 | `CLK: CCCC`，`DATA: =A0= =A1=`。时钟和数据波形每路最多 8 个时隙 |
| pgfgantt | 标题、任务条、分组、里程碑、进度、多种依赖和日期格式 | 已有日期、时长、里程碑和完成-开始依赖。本轮加入分组和进度 | `group 名称` 之后的任务归入该组。`Draft: 3d progress 40` |
| pgfplots | 函数图、散点、折线、柱状、对数轴、图例、轴标签、误差棒、三维图 | 已有函数图、散点、对数轴、双系列图例和间断点。本轮加入轴标签 | `@plot` 正文写 `xlabel: time` 和 `ylabel: gain` |
| listings | 语言高亮、行号、行范围、强调行、标题、折行、行内代码 | 已有原样代码、行号、折行、行范围、行高亮和跨页续行。尚无按语言的语法高亮 | `:::code [lines=2-8 highlight=4] Title` |

## 2. 导航和文献

| 包 | 手册中的常用功能 | TyPiSet 现状 | 本系统文法 |
|---|---|---|---|
| hyperref | 内部跳转、外部链接、书签、PDF 元数据、彩色链接、表单 | 已有重排后的内部跳转、白名单外部链接和标题书签 | `[#id]`、`[文字](#id)`、`[文字](https://doi.org/...)` |
| cleveref | 按类型生成名称、多引用排序压缩、句首大写、页面引用 | 已有组合引用、排序和连续编号压缩。本轮加入句首大写 | `[##id]` 或 `[##a, #b]`。中文标签保持原样 |
| biblatex | 多种条目、字段、排序、样式、引用命令、分段文献表 | 已支持常用 BibTeX 类型、crossref、按引用或作者排序 | `--bib` 与 `@ref`。样式由 Sass 的文献选项控制 |
| natbib | `\citep`、`\citet`、`\citeauthor`、`\citeyear`、注释和同年消歧 | 已有数字、作者年份、叙述式引用和同年后缀。本轮加入只取作者或年份 | `[@key author]`、`[@key year]` |

## 3. 插图和表格

| 包 | 手册中的常用功能 | TyPiSet 现状 | 本系统文法 |
|---|---|---|---|
| graphicx | 宽度、高度、缩放、旋转、裁剪、草稿模式、多种图像格式 | 已有裁剪、等比限宽和直角旋转。仍只导入 PNG 和 JPEG | `@figure` 行内选项 `crop=`、`width=`、`rotate=` |
| caption | 位置、间距、字体、标签分隔、本地化名称 | 已有上下题注、间距和中英文图/表名称 | `caption=top` 或 `caption=bottom`，Sass `caption-gap` |
| subcaption | 子图环境、子题注、子图引用 | 已有 2 至 4 个可跳转子图和自适应排列 | `@panels` 每行 `path \| #id 题注` |
| booktabs | toprule、midrule、bottomrule、cmidrule、行距 | 已有粗细横线和分组线。Sass 可调横线间距 | `@table` 中单独一行 `---` |
| tabularx | 按表格总宽分配 X 列 | 已有固定列、加权弹性列和按内容的最小列宽 | `widths: 80, *, 2*, auto` |
| longtable | 跨页表、重复表头、续表题注、表首表尾 | 已有跨页跨栏重复表头和自定义续表题注 | `continued: 续表说明` |
| multirow | 跨行、跨列合并 | 已有 `^` 跨行和 `>` 跨列 | 单元格写 `^` 或 `>` |

## 4. 专业学术表达

| 包 | 手册中的常用功能 | TyPiSet 现状 | 本系统文法 |
|---|---|---|---|
| amsmath | equation、align、gather、multline、alignat、cases、矩阵、编号控制 | 独立公式和单对齐点 `@align` 已共享编号。尚无文档级多对齐点 | `@align` 每行一个 `&` 或首个顶层关系符 |
| amsthm | 定理样式、无编号变体、证明环境和结束符 | 已有定理类命令、证明和自动结束符 | `@theorem`、`@proof`，可用 `@set` 改标签和编号范围 |
| algorithm2e | 算法、过程、函数、条件、循环、行号和注释 | 已有缩进伪代码、输入输出、行引用。本轮加入命名过程和函数 | `procedure name(args)` 或 `function name(args)` 单独成行，不占行号 |
| siunitx | 数字、单位、角度、不确定度、复合不确定度、表格数字列 | 已有单位换算、单项不确定度和小数对齐。本轮加入两项括号不确定度 | `@measure 1.2(3)(4) V` 显示为两项加减不确定度 |
| mhchem | 分子式、电荷、物态、同位素、结晶水、反应箭头和条件 | 已有离子、电荷守恒和箭头条件。本轮加入同位素和结晶水 | `^14C`、`^227_90Th`、`CuSO4*5H2O` 或 `CuSO4.5H2O` |

## 5. 页面和文字

| 包 | 手册中的常用功能 | TyPiSet 现状 | 本系统文法 |
|---|---|---|---|
| geometry | 纸张、边距、双面装订、页眉页脚计入版心 | 已有页面尺寸、边距、栏数和双面装订线 | `@page` 或 Sass `@page` 的 `gutter` |
| xcolor | 颜色模型、混合、命名色、表格行着色 | 正文颜色可用 Sass。绘图仍使用固定颜色 | 样式表 `color` |
| babel | 语言选择、标题本地化、断词、多语言切换 | 已有中英文标签、字体回退、复杂文字塑形和双向排版 | `@article zh-CN` |
| microtype | 标点悬挂、字宽伸缩、字距、额外字距调整 | 已有中文禁则、悬挂和中英间距。尚无字形伸缩 | 由排版器自动处理，不新增作者命令 |

## 本轮移植的命令

```md
@circuit
  Vin -- I1 2A -- Vout
  Vout -- S1 closed -- GND

@sequence
  Client => Resolver: fetch
  opt hit
  Resolver -> Cache: get
  end
  return: value

@timing
  CLK:  C C C C
  DATA: =A0= =A1= =ZZ= =FF=

@gantt
  group Review
  Draft: 3d progress 40

@plot
  xlabel: time
  ylabel: gain
  x

@algorithm
  procedure scan(items)
  visit(item)

@reaction ^14CH4 + 2O2 -> ^14CO2 + 2H2O
@reaction CuSO4*5H2O -> CuSO4 + 5H2O
@measure 1.2(3)(4) V

[##method] starts the sentence.
[@knuth1984 author] and [@knuth1984 year]
```

示例见 [nuclides.md](../examples/nuclides.md) 和 [acquisition.md](../examples/acquisition.md)。

## 明确暂缓的手册功能

- circuitikz 的晶体管、逻辑门和任意路径。
- pgf-umlsd 的延迟斜箭头和手工层级调整。
- tikz-timing 的宏字符、行内 TikZ 节点。
- pgfplots 的三维图、误差棒和极坐标。
- listings 的按语言语法高亮。
- graphicx 的 PDF、EPS 和 SVG 导入。
- amsmath 的 alignat 多对齐点。
- siunitx 的角度、复数和不确定度说明文字。
- mhchem 的键线、自由基点和沉淀箭头。
- xcolor 的混色表达式和绘图调色板。
- microtype 的字形伸缩。

这些项目仍按论文需要逐项评估，不作为本轮交付。
