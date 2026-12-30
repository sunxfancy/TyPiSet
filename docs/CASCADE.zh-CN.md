# XML + CSS + Condition

[English](CASCADE.md) · [文档契约](FORMAT.zh-CN.md)

一份文档用三类数据描述。XML 表达内容和层级，CSS 表达属性和优先级，Condition 表达规则生效的条件。以下片段是同一个例子的逻辑表示。

~~~xml
<document>
  <section id="intro">
    <h2>Introduction</h2>
    <p>First paragraph.</p>
    <p>Second paragraph.</p>
  </section>
</document>
~~~

~~~scss
$limit: 360pt;
section { color: navy; }
p { font-size: 12pt; }
@media (max-width: $limit) {
  #intro > p:nth-of-type(2) { font-size: 10pt; color: red; }
}
~~~

## 构建

1. 将 Markdown 的章节、标题、段落和显式标签放在同一棵有序元素树中。验证标签配对、属性、标识与引用。代码、公式和领域包的字面正文各有自己的解析边界。结构错误必须在运行样式钩子前报告。
2. Sass 展开变量、嵌套和混入。列表中的每个选择器独立匹配。子选择器只查直接父节点。位置选择器按元素从 1 开始计数，按类型计数时只算同名兄弟。
3. 对匹配的声明，先按普通和重要分组，再按 ID、类与属性及伪类、元素的数量依次比较，最后比较源码顺序。生成从低到高的序列。不能提前丢弃可能在其他尺寸胜出的声明。
4. 子节点从父节点获得可继承属性，然后应用自己的声明。父级选择器权重不参与子级竞争。字号、字面、颜色、首行缩进可继承，左外边距不继承。构建期钩子必须产出数据，不得由条件触发脚本。

## 排版

对每个目标重新求值。条件输入为完整页面的整数宽高，单位为 pt，与分栏后的内容宽度无关。支持 width、height 及其 min- 和 max- 形式。边界包含等号，and 取交集。无条件声明始终生效。不认识的条件必须报错。对每个属性，最后一条启用的声明胜出。先确定样式再测量、断行和分页。不要修改源文档。

| 目标 | 第一段 | 第二段 |
|---|---|---|
| 361×600 | 12 pt，深蓝 | 12 pt，深蓝 |
| 360×600 | 12 pt，深蓝 | 10 pt，红 |
| 320×600 | 12 pt，深蓝 | 10 pt，红 |

## TYPS v14 的物理表示

[示例正文](../examples/cascade.md)和[样式](../examples/cascade.scss)可用下面的命令构建。换尺寸时只需重新执行 export。

~~~sh
typiset build examples/cascade.md cascade.typs --style examples/cascade.scss
typiset export cascade.typs narrow.pdf --target 360x600 --format pdf
typiset export cascade.typs wide.pdf --target 361x600 --format pdf
~~~

XML 是构建期的有序元素树，支持范围见 [TyPiSet Markdown](MARKDOWN.zh-CN.md) 和[源文法](PARSER.zh-CN.md)。v14 只保存排版所需的语义块、基础外观和有序条件声明，无法还原完整 XML 或选择器。无条件赋值可折叠进基础外观并删除同属性较弱的候选。没有剩余条件时沿用 v1–v13 的版本选择。

v14 沿用 v13 的块布局。在每个块的首行缩进之后、图像与公式之前，增加下列小端无符号 32 位字段。零条记录也写入计数。

~~~text
rule_count
repeat rule_count:
    min_width  max_width  min_height  max_height
    property   value_hi   value_lo
~~~

上下限在 0–20000 内，最小值不得大于最大值。每块最多 256 条，每文档最多 262144 条。值等于 `value_hi × 65536 + value_lo`，两段分别不得超过 255 和 65535。拒绝未知属性、无效值和截断记录。

| ID | CSS | 值 / Value |
|---|---|---|
| 1 | font-size | 6–72 pt |
| 2 | font-weight / font-style | 1 normal, 2 bold, 3 italic |
| 3 | margin-left | 0–256 pt |
| 4 | color | 0x000000–0xffffff |
| 5 | text-indent | 0–100 pt |

首版面向文本块。字重和斜体共享字面字段，不能组合。行内元素只支持静态字面覆盖。表格、插图、绘图、组合图和对齐公式不支持条件样式。构建钩子的返回值作为最终静态覆盖。此扩展没有加入分块索引或增量读取。
