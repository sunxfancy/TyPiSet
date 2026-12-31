# C++ 内存中间结构

[English](IR.md) · [文档目录](README.zh-CN.md) · [级联规则](CASCADE.zh-CN.md) · [文档格式](FORMAT.zh-CN.md) · [公开接口](../include/typiset/typiset.hpp)

`DocumentIR` 是选择器匹配完成后的构建快照。它拥有节点、文本、属性、已匹配的规则和 SCSS 页面配置。返回时 QuickJS 上下文已经释放。使用现有 `compile()` 时也经过相同的两步。

## C++20 快速开始

链接 `typiset_compiler`。只读取、排版和导出已有文档时可以单独链接 `typiset_engine`。只需要文档时直接调用 `compile(markdown)`。要同时保存 IR 和文档，使用 `compile_snapshot`，脚本只执行一次。

~~~cpp
#include <typiset/book.hpp>

auto make_book() {
    using namespace typiset;
    CompileOptions options;
    options.root = ".";
    options.styles.css = "p { text-align: right; }";
    auto snapshot = compile_snapshot("## Heading\n\nFirst paragraph.", options);
    return encode_book(snapshot, {.targets = {{320, 480}, {595, 842}}});
}
~~~

`CompileOptions` 持有脚本、样式、资源目录、包和字体路径，可在多次调用间复用。用 `options.fonts.bold` 等路径列表设置各字形，文献包使用 `PackageKind::bibliography`。目录按调用传入，已移除线程默认目录。C++20 指定初始化器按字段声明顺序填写。

样式按职责分组，例如 `appearance.paragraph.alignment = TextAlign::center`、`appearance.paragraph.white_space = WhiteSpace::pre` 和 `appearance.breaks.widows = 2`。段间距单位为点，负值表示自动。字距和词距单位为千分之一点。合并出版物时用 `auto [bytes, stats] = merge_publications(paths)` 获取数据和统计。读取器返回的视图只在所属数据有效时可用。

## 编辑 IR 后排版

~~~cpp
#include <typiset/typiset.hpp>

void example() {
    using namespace typiset;
    Stylesheet sheet;
    sheet.css = "p {font-size:12pt;} @media (max-width:360pt){p{font-size:10pt;}}";
    auto ir = compile_ir("First paragraph.", {.styles = sheet});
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

## 处理错误

[error.hpp](../include/typiset/error.hpp) 定义了项目主动报告的错误。捕获 `typiset::Error` 后，按 `code()` 分支处理。要在异常处理结束后保存报告，可以复制 `diagnostic()` 返回的对象。内存分配失败等标准库异常仍可能直接传出。

~~~cpp
#include <typiset/typiset.hpp>
#include <iostream>

void check_source(const std::string& source) {
    try {
        typiset::compile(source);
    } catch (const typiset::Error& error) {
        const auto& report = error.diagnostic();
        if (error.code() == typiset::ErrorCode::encoding) {
            std::cerr << "请检查 UTF-8 编码。\n";
        }
        std::cerr << typiset::format_diagnostic(report) << '\n';
    }
}
~~~

`error_name(code)` 返回与命令行相同的错误码。参数错误使用 `argument`，范围错误使用 `range`，文件访问失败使用 `io`。编译、排版和导出错误按来源区分，例如 `source`、`script`、`math`、`layout` 和 `pdf`。`message` 只含具体原因，`what()` 包含格式化后的完整报告。

命令前加 `--diagnostics=json`，失败时从标准错误读取 JSON 报告。命令用法错误返回 2，执行失败返回 1。例如稿件第二行以保留控制字符开头，第一行为三个 ASCII 字符和一个换行符。

~~~sh
typiset --diagnostics=json build paper.md paper.typs
~~~

~~~json
{"code":"source","severity":"error","message":"reserved input character","suggestion":"Remove the control character or replace it with a space.","source":"paper.md","line":2,"column":1,"byte_offset":4}
~~~

位置字段在可确定时提供。行列从 1 开始，字节偏移从 0 开始。输入检查忽略开头的 UTF-8 BOM，保留原始换行符的字节宽度，按 Unicode 码点计列。脚本语法位置沿用 UTF-16 单元。`expanded` 表示展开后的文档行号，不能直接当作原稿行号。脚本捕获原生异常后若再抛出其他错误，报告以最终抛出的错误为准。

### 一次收集多个问题

`compile_report` 在同一次构建中收集诊断。只有警告时，`result` 仍包含完整快照。出错时它为空，已收集的问题保留在 `diagnostics` 中。只需遇错即停时仍可调用 `compile` 和 `compile_snapshot`。

~~~cpp
#include <typiset/book.hpp>
#include <iostream>

std::optional<std::string> build(std::string source) {
    auto report = typiset::compile_report(std::move(source));
    for (const auto& item : report.diagnostics) {
        std::cerr << typiset::format_diagnostic(item) << '\n';
    }
    if (!report.result) {
        return std::nullopt;
    }
    return typiset::encode_book(*report.result);
}
~~~

- 输入检查可同时定位多处非法 UTF-8 和控制字符。输入无效时不会运行脚本。公式引用和脚注检查也会收集独立的缺失引用。遇到不能安全恢复的错误时，当前阶段停止。
- 正文内嵌的 BOM 和标题跳级属于警告，不会自动修改内容。`severity` 区分 `warning` 和 `error`，`suggestion` 提供可用的修复建议。
- 最多保留 20 条警告和 100 条可恢复错误。超过警告上限会提示省略，超过错误上限会报告停止。
- 命令行 `build` 自动使用此接口。JSON 模式下，无诊断时不输出，单条返回对象，多条返回数组。仅有警告时退出码为 0。编译失败时不会写入或覆盖输出文件。
