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
- **下一阶段**　多文件工程、XML 元数据、将 SCSS 编译成声明式约束、资源压缩、Unicode 文字塑形及中日韩文字断行。
- **论文出版**　公式、插图、表格、交叉引用、分页约束、交互式阅读器以及 HTML 和 EPUB 输出。
