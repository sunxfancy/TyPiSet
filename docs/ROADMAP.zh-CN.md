# TyPiSet 逐包移植路线图

[English](ROADMAP.md) · [工程样例](../examples/engineering.md) · [Markdown](MARKDOWN.zh-CN.md) · [文档格式规范](FORMAT.zh-CN.md)

包名链接指向 CTAN。优先级按论文写作中的复用价值和实现依赖安排，不代表下载量排名。数学公式延续已支持的 TeX 语法，其余能力采用 TyPiSet 的 DSL 和 Sass。规划中的模块名可调整。各包用户手册中的常用功能、已交付能力和对应文法见 [LaTeX 功能对照](LATEX_MAP.zh-CN.md)。

[第六阶段多语种样例](../examples/scripts.md)

每行作为一个独立工作项。交付时提供最小文稿、错误输入、序列化往返测试、宽窄两版 PDF、独立阅读器一致性验证和中英文文档。旧版 TYPS 应保持可读，JS 只在编译期运行。跨平台完成状态按 Windows、macOS 和 Linux 实测分别记录。

## 1 · 本轮已交付的子集与后续工作

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 1 | [circuitikz](https://ctan.org/pkg/circuitikz) | circuit | R、C、L、电压源、电流源、二极管、开关、极性和节点 | 晶体管和逻辑门 |
| 2 | [pgf-umlsd](https://ctan.org/pkg/pgf-umlsd) | sequence | 请求、返回、自调用、激活条、嵌套调用和 opt/alt/loop | 延迟消息 |
| 3 | [tikz-timing](https://ctan.org/pkg/tikz-timing) | timing | 0/1/X/Z、时钟和带标签的数据单元 | 总线跳变标记 |
| 4 | [pgfgantt](https://ctan.org/pkg/pgfgantt) | gantt | 日期、时长、依赖、里程碑、分组和进度 | 开始-开始依赖 |
| 5 | [pgfplots](https://ctan.org/pkg/pgfplots) | plot / charts | 函数图、散点、对数轴、图例、间断点和轴标签 | 误差棒 |
| 6 | [listings](https://ctan.org/pkg/listings) | listings | 原样代码、行号、折行、行范围和行高亮 | 按语言的语法高亮 |

## 2 · 导航和文献

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 7 | [hyperref](https://ctan.org/pkg/hyperref) | links | 内部跳转、白名单外部链接和标题书签 | PDF 元数据 |
| 8 | [cleveref](https://ctan.org/pkg/cleveref) | refs | 组合引用、编号压缩、本地化连接词和句首大写 | 页面引用 |
| 9 | [biblatex](https://ctan.org/pkg/biblatex) | bibliography | 常用条目、crossref 和排序 | 分段文献表 |
| 10 | [natbib](https://ctan.org/pkg/natbib) | citations | 数字、作者年份、叙述式、同年后缀，以及只取作者或年份 | 引用前后注释 |

## 3 · 插图与表格

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 11 | [graphicx](https://ctan.org/pkg/graphicx) | figures | 裁剪、等比限宽和直角旋转 | 矢量插图 |
| 12 | [caption](https://ctan.org/pkg/caption) | captions | 上下题注、间距和本地化名称 | 题注字体 |
| 13 | [subcaption](https://ctan.org/pkg/subcaption) | panels | 可跳转、自适应子图和分栏权重 | 子图单独旋转策略 |
| 14 | [booktabs](https://ctan.org/pkg/booktabs) | tables | 粗细横线、分段线和横线间距 | 局部横线 |
| 15 | [tabularx](https://ctan.org/pkg/tabularx) | tables | 固定列、加权弹性列和内容最小列宽 | 跨列表头 |
| 16 | [longtable](https://ctan.org/pkg/longtable) | tables | 跨页跨栏重复表头和续表题注 | 表尾说明 |
| 17 | [multirow](https://ctan.org/pkg/multirow) | tables | 跨行和跨列合并 | 合并单元格内换行 |

## 4 · 专业学术表达

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 18 | [amsmath](https://ctan.org/pkg/amsmath) | math | 单对齐点、逐行编号，并与独立公式共用编号 | 多对齐点 |
| 19 | [amsthm](https://ctan.org/pkg/amsthm) | academic | 证明结束标志、按节计数和证明样式 | 自定义定理样式 |
| 20 | [algorithm2e](https://ctan.org/pkg/algorithm2e) | algorithms | 行链接、引导线、跨页续号和命名过程 | 块折叠 |
| 21 | [siunitx](https://ctan.org/pkg/siunitx) | units | 单项或两项误差、指数和小数列对齐 | 角度和不确定度说明 |
| 22 | [mhchem](https://ctan.org/pkg/mhchem) | chemistry | 离子、电荷守恒、反应条件、同位素和结晶水 | 键线和自由基点 |

## 5 · 页面和文字基础能力

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 23 | [geometry](https://ctan.org/pkg/geometry) | page | 页面尺寸、边距和双面装订线 | 文中改版心 |
| 24 | [xcolor](https://ctan.org/pkg/xcolor) | paint | Sass 文字颜色 | 绘图调色板 |
| 25 | [babel](https://ctan.org/pkg/babel) | language | 中英文标签、字体回退、塑形和双向排版 | 更多语言的断词 |
| 26 | [microtype](https://ctan.org/pkg/microtype) | typography | 中文禁则、悬挂与中英间距 | 字宽微调 |

## 6 · 字体与复杂文字

已实现真实粗斜体匹配、字形簇塑形、逐行双向排序和 PDF 逻辑文本映射。

## 7 · 字体轮廓与文本提取

[字体样张](../examples/outlines.md) 覆盖 CFF1 和整簇回退。测试覆盖可变 CFF2 字重和双向 PDF 全文提取。
