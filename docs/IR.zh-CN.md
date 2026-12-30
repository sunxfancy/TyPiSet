# C++ 内存中间结构

[English](IR.md) · [文档目录](README.zh-CN.md) · [级联规则](CASCADE.zh-CN.md) · [文档格式](FORMAT.zh-CN.md) · [公开接口](../include/typiset/typiset.hpp)

`DocumentIR` 是选择器匹配完成后的构建快照。它拥有节点、文本、属性、已匹配的规则和 SCSS 页面配置。返回时 QuickJS 上下文已经释放。使用现有 `compile()` 时也经过相同的两步。

~~~cpp
#include <typiset/typiset.hpp>

void example() {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "p {font-size:12pt;} @media (max-width:360pt){p{font-size:10pt;}}";
    auto ir = compile_ir("First paragraph.", "", sheet);
    auto& paragraph = ir.nodes.at(ir.nodes.at(0).children.at(0));
    paragraph.text = "Revised paragraph.";
    auto small = paragraph.css.resolved({320, 600});
    auto document = lower_ir(ir);
    auto narrow = layout(document, {320, 600});
    auto wide = layout(document, {595, 842});
    auto bytes = encode(document);
}
~~~

## 如何读取和修改

- `nodes[0]` 为 `document`。`NodeId` 是本次编译内的数组下标，`children` 保存有序子节点。`parent` 指向父节点，根节点的父索引为 0。跨版本书签不能使用此下标。
- `XmlNode.css` 包含合并后的基础样式与按优先级排序的 `StyleRule`。每条规则含 `condition` 和 `declaration`。调用 `resolved(target)` 返回新的外观，不修改候选规则。原先直接访问规则字段的 C++ 代码需改用 `rule.condition.min_width` 和 `rule.declaration.value` 等路径。
- `flow` 按输入排版块的顺序排列。普通正文从节点取值。前缀携带标题或组件信息，有行内标记的内容和原始语法可在 `payload` 中保留转换结果。`content(ir.nodes)` 返回该行实际正文。节点 0 也用于没有元素归属的原始行。
- `lower_ir()` 读取当前节点外观和文本，处理论文、数学、图片和字体，并生成可重复排版的 `Document`。相对图片路径以传入的 `root` 为基准。以此入口修改普通正文或已匹配的节点规则无需重跑脚本。修改选择器、结构、继承来源或行内标记时，应重新运行 `compile_ir()`。它不会在 `lower_ir()` 中重新匹配或执行钩子。

## 持久化边界

`dump_xml()` 导出元素树，供检查以及 [`<<<` / `>>>` 转换用例](CONVERT.zh-CN.md) 对照。

`DocumentIR` 为编译期结构。`decode()` 读取已排版准备好的 `Document`，保留可用条件声明，不能反推出原 XML 树、源选择器或脚本。TYPS v1–v14 的字节布局未改。行内 span 的颜色和下划线使用 v16。当前仍需完整构建节点和排版块，长书的[按需读取与检查点](PAGING.zh-CN.md)是独立工作。
