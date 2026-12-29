# TyPiSet 逐包移植路线图

[English](ROADMAP.md) · [工程样例](examples/engineering.md)

包名链接指向 CTAN。优先级按论文写作中的复用价值和实现依赖安排，不代表下载量排名。数学公式延续已支持的 TeX 语法，其余能力采用 TyPiSet 的 DSL 和 Sass。规划中的模块名可调整。

**下一个里程碑**　页面几何、色彩、多语言与微排版。第四阶段样例见[多行公式](examples/align.md)。

每行作为一个独立工作项。交付时提供最小文稿、错误输入、序列化往返测试、宽窄两版 PDF、独立阅读器一致性验证和中英文文档。旧版 TYPS 应保持可读，JS 只在编译期运行。跨平台完成状态按 Windows、macOS 和 Linux 实测分别记录。

## 1 · 本轮已交付的子集与后续工作

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 1 | [circuitikz](https://ctan.org/pkg/circuitikz) | circuit | RLC 主线与接地支路 | 增加电源、二极管，核对极性和节点 |
| 2 | [pgf-umlsd](https://ctan.org/pkg/pgf-umlsd) | sequence | 请求、虚线返回 | 自调用、激活区间和嵌套调用 |
| 3 | [tikz-timing](https://ctan.org/pkg/tikz-timing) | timing | 等长二值波形 | 加入未知态和高阻态，核对边沿 |
| 4 | [pgfgantt](https://ctan.org/pkg/pgfgantt) | gantt | 日期、时长、多依赖 | 里程碑与依赖箭头，跨年日期消歧 |
| 5 | [pgfplots](https://ctan.org/pkg/pgfplots) | plot / charts | 单系列数据图和双函数图 | 散点图、对数轴、图例和断点回归 |
| 6 | [listings](https://ctan.org/pkg/listings) | listings | 原样代码、行号、折行 | 行范围、高亮及跨页续行 |

## 2 · 导航和文献

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 7 | [hyperref](https://ctan.org/pkg/hyperref) | links | 重排后 PDF 内部跳转 | 书签和外部链接 |
| 8 | [cleveref](https://ctan.org/pkg/cleveref) | refs | 组合引用与编号压缩 | 本地化标签和连接词 |
| 9 | [biblatex](https://ctan.org/pkg/biblatex) | bibliography | 三类 BibTeX 条目 | 扩展条目与排序 |
| 10 | [natbib](https://ctan.org/pkg/natbib) | citations | 数字、作者年份与叙述式引用 | 区分同作者同年份文献 |

## 3 · 插图与表格

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 11 | [graphicx](https://ctan.org/pkg/graphicx) | figures | 裁剪与等比限宽 | 旋转与矢量插图 |
| 12 | [caption](https://ctan.org/pkg/caption) | captions | 上下题注 | 题注间距和本地化 |
| 13 | [subcaption](https://ctan.org/pkg/subcaption) | panels | 可跳转、自适应子图 | 更细的子图布局策略 |
| 14 | [booktabs](https://ctan.org/pkg/booktabs) | tables | 粗细横线与分段线 | 横线间距控制 |
| 15 | [tabularx](https://ctan.org/pkg/tabularx) | tables | 固定与加权弹性列 | 按内容确定最小列宽 |
| 16 | [longtable](https://ctan.org/pkg/longtable) | tables | 跨页跨栏重复表头 | 自定义续表题注 |
| 17 | [multirow](https://ctan.org/pkg/multirow) | tables | 跨行合并与分页保护 | 横向合并单元格 |

## 4 · 专业学术表达

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 18 | [amsmath](https://ctan.org/pkg/amsmath) | math | 公共轴、逐行编号与换行 | 多对齐点与独立公式共用编号 |
| 19 | [amsthm](https://ctan.org/pkg/amsthm) | academic | 证明结束标志与按节计数 | 证明专属样式和结束标记位置 |
| 20 | [algorithm2e](https://ctan.org/pkg/algorithm2e) | algorithms | 行链接、引导线和跨页续号 | 块折叠和命名过程 |
| 21 | [siunitx](https://ctan.org/pkg/siunitx) | units | 误差、指数与小数列对齐 | 复合误差和表格科学计数 |
| 22 | [mhchem](https://ctan.org/pkg/mhchem) | chemistry | 离子、电荷守恒与反应条件 | 同位素与结晶水点号 |

## 5 · 页面和文字基础能力

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 23 | [geometry](https://ctan.org/pkg/geometry) | page | 按尺寸配置页面 | 双面内外边距和装订线 |
| 24 | [xcolor](https://ctan.org/pkg/xcolor) | paint | 内置绘图颜色 | Sass 命名色、文本与矢量一致着色 |
| 25 | [babel](https://ctan.org/pkg/babel) | language | 待实现 | 先接入 Unicode 字体塑形，再验证多语言断行和题注 |
| 26 | [microtype](https://ctan.org/pkg/microtype) | typography | 基本字宽与空格调整 | 标点悬挂与字宽微调的可复现样张 |
