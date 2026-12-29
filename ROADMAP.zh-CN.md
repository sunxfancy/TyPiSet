# TyPiSet 逐包移植路线图

[English](ROADMAP.md) · [工程样例](examples/engineering.md)

包名链接指向 CTAN。优先级按论文写作中的复用价值和实现依赖安排，不代表下载量排名。数学公式延续已支持的 TeX 语法，其余能力采用 TyPiSet 的 DSL 和 Sass。规划中的模块名可调整。

**下一个里程碑**　从跨行引用点击跳转到后文插图。编译时保留目标 ID 和引用区间，阅读器重排后再解析页面坐标。用同一套定位逻辑支撑组合引用和文献跳转。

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
| 7 | [hyperref](https://ctan.org/pkg/hyperref) | links | 已有引用文字 | 在两种页面尺寸点击跨页引用，跳到正确目标 |
| 8 | [cleveref](https://ctan.org/pkg/cleveref) | refs | 单个具名引用 | 按目标类型合并并压缩连续编号 |
| 9 | [biblatex](https://ctan.org/pkg/biblatex) | bibliography | 手工文献条目 | 导入 .bib 文章、图书和会议记录，诊断重复键 |
| 10 | [natbib](https://ctan.org/pkg/natbib) | citations | 数字引用 | 同一数据切换作者年份与数字，支持叙述式引用 |

## 3 · 插图与表格

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 11 | [graphicx](https://ctan.org/pkg/graphicx) | figures | 位图插入 | 裁剪、限宽、保留比例和缺失资源诊断 |
| 12 | [caption](https://ctan.org/pkg/caption) | captions | 基本图题 | 统一图表计数与题注位置，分页不分离 |
| 13 | [subcaption](https://ctan.org/pkg/subcaption) | panels | 待实现 | 双图宽页并排、窄页堆叠，子图可引用 |
| 14 | [booktabs](https://ctan.org/pkg/booktabs) | tables | 三线表 | 分组横线和表头间距 |
| 15 | [tabularx](https://ctan.org/pkg/tabularx) | tables | 等宽列 | 固定列与弹性列分配剩余宽度 |
| 16 | [longtable](https://ctan.org/pkg/longtable) | tables | 按整行分页 | 长表跨三页重复表头和续表标记 |
| 17 | [multirow](https://ctan.org/pkg/multirow) | tables | 待实现 | 跨行单元格避开分页并诊断重叠 |

## 4 · 专业学术表达

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 18 | [amsmath](https://ctan.org/pkg/amsmath) | math | 原生公式子集 | 多行对齐、逐行编号和窄栏断行 |
| 19 | [amsthm](https://ctan.org/pkg/amsthm) | academic | 定理、证明与计数器 | 证明结束标记与共享编号重置 |
| 20 | [algorithm2e](https://ctan.org/pkg/algorithm2e) | algorithms | 缩进伪代码 | 分支引导线、行引用和跨页续号 |
| 21 | [siunitx](https://ctan.org/pkg/siunitx) | units | 量纲转换 | 误差记法、科学计数与小数点对齐 |
| 22 | [mhchem](https://ctan.org/pkg/mhchem) | chemistry | 中性反应式守恒 | 离子、电荷守恒和箭头条件 |

## 5 · 页面和文字基础能力

| 序号 | CTAN | TyPiSet | 当前能力 | 下一步验收 |
|---|---|---|---|---|
| 23 | [geometry](https://ctan.org/pkg/geometry) | page | 按尺寸配置页面 | 双面内外边距和装订线 |
| 24 | [xcolor](https://ctan.org/pkg/xcolor) | paint | 内置绘图颜色 | Sass 命名色、文本与矢量一致着色 |
| 25 | [babel](https://ctan.org/pkg/babel) | language | 待实现 | 先接入 Unicode 字体塑形，再验证多语言断行和题注 |
| 26 | [microtype](https://ctan.org/pkg/microtype) | typography | 基本字宽与空格调整 | 标点悬挂与字宽微调的可复现样张 |
