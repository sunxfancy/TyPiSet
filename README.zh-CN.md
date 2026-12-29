# Tyπ · TyPiSet

[English](README.md) · [简体中文](README.zh-CN.md)

**论文只编译一次。打印时沿用作者指定的版式，在小屏幕上按可用宽度重新排版。**

TyPiSet 是用 C++20 编写的文档编译器与排版引擎。`.typs` 文件保存阅读顺序、语义块和排版约束，阅读器提供页面尺寸。作者可以为期刊指定双栏版式，同时让其他尺寸自动重排。

**0.1.0 原型**已在 Windows 上用 MSVC 构建并导出示例。[CI 配置](.github/workflows/ci.yml)覆盖 Windows、macOS 和 Linux，后两个平台尚待验证。二进制格式仍可能调整。

## 用同一篇论文生成两种版式

在仓库根目录运行以下命令。需要 CMake 3.28 以上版本和支持 C++20 的 C/C++ 工具链。首次配置会下载固定提交的 [QuickJS-NG](https://github.com/quickjs-ng/quickjs) 和 [ZeroErr](https://github.com/sunxfancy/zeroerr) 源码包，并校验 SHA-256。配置时传入 `-DBUILD_TESTING=OFF` 可跳过测试和 ZeroErr。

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

[示例论文](examples/paper.md)首行为 `@page 595 842 42 2 10`。五个整数依次表示页宽、页高、四边统一页边距、栏数和正文字号。长度单位为磅（每英寸 72 磅），栏间距固定为 16 磅。

| 目标尺寸 | 命中规则 | 示例结果 |
| --- | --- | --- |
| 595 × 842 磅 | 精确匹配，页边距 42 磅，正文 10 磅 | 1 页双栏 |
| 320 × 600 磅 | 默认规则，页边距 26 磅，正文 12 磅 | 2 页单栏 |

宽高必须同时匹配。若作者没有另行指定，595 × 841 会使用默认规则。默认页边距取 36 磅、页宽的 1/12、页高的 1/12 三者中的最小值，向下取整。同一尺寸重复定义会报错。页面尺寸与输出格式独立选择，首个输出后端是 PDF。

## 用 Sass 编写参数化样式表

安装 Node.js 20.19 或更高版本，在仓库根目录运行以下命令。在 CMake 配置前执行 npm 安装即可启用样式集成测试。命令行程序通过构建时记录的源码路径查找 [Sass 适配器](tools/style.mjs)，编译带样式的文档时需保留源码目录。

```sh
npm ci --ignore-scripts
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

Dart Sass 负责变量、运算、函数和混入。适配器只接受包含上述四项属性的完整 `@page` 规则。长度用整数磅，栏数用整数。名称是可选标签，实际按宽高选择配置。样式表会整体覆盖 Markdown 中尺寸相同的配置。同一来源重复定义尺寸或使用不支持的属性都会导致编译失败。当前未支持元素选择器、层叠和媒体查询。

只有计算后的数值会写入现有的 TYPS 配置表。阅读和导出不依赖 Node.js 或源样式表。

## 期刊论文

```sh
typiset build examples/article.md article.typs
typiset export article.typs article.pdf --target 595x842 --format pdf
typiset export article.typs mobile.pdf --target 320x600 --format pdf
```

首个非空行写 `@article`，完整用法见[示例论文](examples/article.md)。唯一的一级标题 `#` 后可用 `@author`、`@affiliation`、`@abstract`、`@keywords` 分行指定作者、单位、摘要和关键词。这些字段均跨栏。用 `##`、`###` 等标题生成章节编号，不可跳级。正文以 `[@key]` 引用，文末每行用 `@ref key 文献内容` 定义一条文献。文献按首次引用顺序编号，引用未定义或重复定义会报错。

论文模式按 Times 比例字体测量字宽，在词距允许时两端对齐。排版时优先保持标题与正文相邻、避免段落首尾单行落在不同栏，并平衡末页栏高、添加页码。论文写入 TYPS v2，在每个语义块级别后增加一个角色整数。普通文档仍写入 v1，新版阅读端兼容两者。目前限可打印 ASCII，文献条目由作者手工编排，暂不解析 BibTeX。

## TeX 数学公式与 JavaScript 接口

[Markdown 源稿](examples/math.md) · [QuickJS 示例](examples/math.js) · [Node 接口](tools/math.mjs)

构建时使用 Node.js 20.19 或更高版本。先安装依赖，再运行 CMake 配置即可注册集成测试。公式编译使用 MathJax 4 的基础包、AMS 包和 New Computer Modern 字形轮廓。构建时请保留源码目录中的辅助程序。

```sh
npm ci --ignore-scripts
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

```js
// Node.js (ES module)
import { renderMath } from "./tools/math.mjs";
const { svg, width, ascent, descent } =
  await renderMath(String.raw`\sqrt{x^2+1}`, { display: true });
```

行内公式用 `$...$` 或 `\(...\)`。独立公式另起一行，以 `$$` 或 `\[` 开始，用 `$$` 或 `\]` 结束，可以跨多行。在公式内写 `\label{key}` 即可编号，正文用 `\eqref{key}` 引用，允许先引用后定义。无标签公式不编号。

QuickJS 的行内、独立公式及引用函数返回 Markdown 片段。同步的 `render` 和 Node 异步接口都返回 SVG，以及以 em 为单位的宽度、基线上高度和基线下深度。QuickJS 每次显式预览都会启动一个 Node 进程。批量生成时建议使用片段函数，编译器会另行集中处理整篇文档，并缓存相同公式。

TYPS v3 保存 TeX 源码、尺寸与矢量轮廓。阅读和导出 PDF 可离线运行，无需 JS。排版时公式整体换行，行高随公式调整，超宽公式按栏宽缩小。含公式的文档采用比例字体排版引擎，无公式文档沿用 v1、v2。PDF 中的公式以轮廓绘制，提取文本时不包含公式。当前支持分式、根号、上下标、求和、积分及矩阵等子集，不支持完整 LaTeX 文档、任意宏包和公式内部自动断行。

## 架构

### 1. 解析与编译 · `typiset_compiler`

[编译器](src/compiler.cpp)将 Markdown 文件读入内存。可选的[构建脚本](examples/build.js)通过全局字符串 `markdown` 读取源文档，脚本求值结果必须为字符串。只运行可信脚本。QuickJS-NG 仅由编译端链接。编译器识别标题和段落、合并段内软换行、检查页面几何约束，再序列化结果。文件中不包含脚本或字节码。

[编解码器](src/format.cpp)依次写入四字节魔数 `TYPS`、版本号 1、配置数量与配置表、语义块数量与语义块序列。每项配置包含指令中的五个字段。每个语义块保存标题级别（0 表示段落）、文本字节数和文本。整数均为小端无符号 32 位。解码器会拒绝未知版本、非法计数、截断数据和多余尾部字节。

### 2. 约束求解、排版与渲染 · `typiset_engine`

[排版引擎](src/layout.cpp)选择目标配置，计算断行，依阅读顺序填充各栏，生成带页面坐标的文本行。[PDF 后端](src/pdf.cpp)据此写出页面。阅读器可以单独链接引擎，在窗口变化时复用已解码的文档。也可以通过[公开接口](include/typiset/typiset.hpp)直接导出。

```cpp
#include <typiset/typiset.hpp>

auto render(const std::string& bytes, typiset::Target target) {
    auto document = typiset::decode(bytes);
    return typiset::pdf(typiset::layout(document, target));
}
```

## 版面复现与性能

写作预览与导出应共用同一排版函数。[测试](tests/pipeline.cpp)覆盖目标匹配、分栏变化、同一构建下重复导出的 PDF 字节一致性、脚本剥离和异常输入。精确配置可以固定页面几何参数。若要跨版本、跨平台复现论文版面，还需要嵌入字体、固定文字塑形规则版本，并对照参考版面做回归测试。

当前每次调用都会重新排完整篇文档。实时缩放是设计目标。下一步将缓存段落测量结果，只重新计算受影响的页面，并用长篇论文测量窗口缩放时的延迟。

## 能力范围

- **已实现**　单文件 Markdown 子集（井号标题与段落）、可打印 ASCII、Courier 字体、1 至 4 栏、宽高各 120 至 20,000 磅。过长单词按字符切分，行内 Markdown 标记按原文显示。
- **下一阶段**　多文件工程、XML 元数据、元素级样式、资源压缩、Unicode 文字塑形及中日韩文字断行。
- **论文出版**　插图、表格、交叉引用、可配置分页约束、交互式阅读器以及 HTML 和 EPUB 输出。
