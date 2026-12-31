# TyPiSet C++20 工具约定

[English](CODING.md) · [构建指南](../cmake/README.zh-CN.md) · [模块与调用路径](MODULES.zh-CN.md)

适用于 `include/`、`src/`、`tests/` 和 `examples/` 中自有的 C++ 代码。保持第三方源码、生成文件和测试基准原样。格式整理与行为修改分开提交。

## 格式与命名

- [clang-format](../.clang-format) 使用 4 空格缩进、100 列、LF，左花括号跟在声明后。函数定义之间留空行。指针和引用贴类型，例如 `const Document& document`。保留头文件顺序，部分内部头文件依赖包含位置。
- 类型使用 `PascalCase`，命名空间、函数、参数和局部变量使用 `snake_case`。每条语句声明一个变量。条件和循环使用花括号。避免为了消除命名告警批量重命名已有公开接口。
- [clang-tidy](../.clang-tidy) 检查悬空引用、移动后使用、窄化转换、无效复制和可读性。先检查控制流和取值范围，再决定如何修改。Linux CI 将项目告警视为错误。
- [内部命名规则](../src/.clang-tidy)要求成员和枚举值使用 `snake_case`，私有成员以 `_` 结尾，全局和静态常量使用 `kPascalCase`。公开成员和枚举值同样使用 `snake_case`。
- 编译、读写和索引共用[文档上限](../src/document_limits.hpp)。拆分长函数时按职责划分，例如先确定断行位置，再生成字形和链接。

## 编译数据库

[clangd](../.clangd) 从 `build-clang/compile_commands.json` 读取 CMake 的 C++20 参数、依赖目录和生成头文件路径。选择对应平台的命令，保留日常使用的构建目录。新增源文件或更改构建选项后重新配置。

```sh
# Windows x64 Developer PowerShell
cmake -S . -B build-clang -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl

# Linux / macOS
cmake -S . -B build-clang -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
```

## 检查单个文件

```sh
clang-format --dry-run --Werror src/shaping.cpp
clang-format -i src/shaping.cpp
clang-tidy --verify-config
clang-tidy -p build-clang src/shaping.cpp
```

统一格式以 clang-format 20.1.8 为基准。第二条命令会修改文件，其余命令只检查。clangd 编辑时只运行快速检查，提交前用 clang-tidy 检查相关的 .cpp。内部头文件应通过包含它的翻译单元检查。

## 全量检查

使用启用编译器与测试的完整构建，先生成所需头文件。检查脚本会报告编译数据库中缺失的自有源文件。

```sh
python tools/check_cpp.py --format-only
python tools/check_cpp.py --build build-clang --jobs 4
```

所有旧版兼容性测试均参与编译和静态检查。默认运行 `coverage_layout`。另四组保留旧版输出断言，使用 `-DTYPISET_LEGACY_COVERAGE=ON` 重新配置后，运行 `ctest --test-dir build-clang -R "^coverage_" --output-on-failure` 可检查全部五组。

## 排版引擎的模块边界

| 需要改动的行为 | 实现入口 | 约束 |
| --- | --- | --- |
| 样式和语言 | [扩展属性](../src/style_properties.hpp)、[格式验证](../src/format.cpp)、[本地化](../src/localization.cpp) | 保持已有序列化编号。新增属性要定义取值范围，并验证读写往返。 |
| 段落和字形 | [段落](../src/paragraph.cpp)、[Unicode 换行](../src/unicode_wrap.cpp)、[塑形](../src/shaping.cpp) | 两条路径共用字距设置。每次调用显式传入塑形选项，链接和样式使用源文本的 UTF-8 字节偏移。 |
| 块和表格 | [块布局](../src/block_layout.cpp)、[表格](../src/grid.cpp) | 根据给定宽度生成行盒。需要跨块协调时才修改 [文章编排](../src/typeset.cpp)。 |
| 分页和页面修饰 | [分页](../src/pagination.cpp)、[页面修饰](../src/page_decoration.cpp) | 影响可用空间的约束在分页前处理。页眉、页码和边注在分页后定位。 |
| 增量排版 | [布局对象](../src/layout_object.cpp)、[文章会话](../src/article_session.cpp)、[测量缓存](../src/measurements.cpp) | 布局对象管理区域断点，会话维护文章编辑。更改缓存时比较增量输出与完整重排。 |

同一职责的代码尽量放在一起。只有调用边界、复用或编译依赖需要时才分文件，在内部头文件声明共享接口。私有成员使用下划线后缀，枚举值使用小写下划线，常量使用 `kPascalCase`。

在 CMake 配置时加上 `-DTYPISET_WARNINGS=ON` 可启用项目目标的额外警告。CI 用 clang-format 20.1.8 检查格式，用 clang-tidy 20.1.0 检查所有自有 C++ 编译单元。使用 GCC 生成检查用编译数据库时加上 `-DCMAKE_CXX_SCAN_FOR_MODULES=OFF`，避免将 GCC 专用模块参数传给 Clang。

## 编译、导出与验证

- [编译器](../src/compiler.cpp) 负责源文本规范化和阶段顺序。数学公式隔离后，[链接转换](../src/lower_links.cpp) 先处理脚注，再按最终字节位置生成链接。QuickJS 类型只在脚本适配层使用。
- [参考文献解析](../src/bibliography.cpp) 生成记录。[格式化](../src/bibliography_format.cpp) 生成条目文本，[引用处理](../src/citation.cpp) 负责正文引用和分组。更改标点或引文显示方式时，保持解析规则独立。
- [复合块布局](../src/composite_layout.cpp) 返回首个尚未消费的块索引。文章编排器根据整组的最后一块处理分页约束。
- [PDF 入口](../src/pdf.cpp) 维护对象编号、链接目标和交叉引用表。[文档处理](../src/pdf_document.cpp) 处理页码替换与表单。[页面内容](../src/pdf_content.cpp) 生成绘制指令并报告每页使用的资源。新增对象时同步检查前向链接的编号。

在启用测试的 Release 构建中运行以下命令。多配置生成器的可执行文件通常位于 Release 子目录。

```sh
ctest --test-dir build -C Release -R architecture --output-on-failure
cmake --build build --config Release --target typiset_layout_benchmark
./build/typiset_layout_benchmark 1000 7
```

[架构检查](../tests/check_architecture.py) 从 CMake 目标源文件和公开头文件追踪字面量包含路径，检查分层约束与循环。宏展开、生成头文件内部和链接符号不在检查范围内。

[基准](../tests/layout_benchmark.cpp) 的参数是段落数和奇数次采样数。每次编辑中间一段，比较增量和完整排版生成的 PDF 字节。耗时为各阶段中位数，增量耗时只含重排。Linux 和 macOS 上的峰值常驻内存覆盖整个进程。比较时使用相同构建选项和输入，空闲时交替运行两个版本。CI 只验证结果一致性。
