# TyPiSet C++20 工具约定

[English](CODING.md) · [构建指南](../cmake/README.zh-CN.md)

适用于 `include/`、`src/` 和 `tests/` 中自有的 C++ 代码。保持第三方源码、生成文件和测试基准原样。已有代码按模块逐步迁移，格式整理与行为修改分开提交。

## 格式与命名

- [clang-format](../.clang-format) 使用 4 空格缩进、100 列、LF，左花括号跟在声明后。函数定义之间留空行。指针和引用贴类型，例如 `const Document& document`。保留头文件顺序，部分内部头文件依赖包含位置。
- 类型使用 `PascalCase`，命名空间、函数、参数和局部变量使用 `snake_case`。每条语句声明一个变量。条件和循环使用花括号。避免为了消除命名告警批量重命名已有公开接口。
- [clang-tidy](../.clang-tidy) 检查悬空引用、移动后使用、窄化转换、无效复制和可读性。先检查控制流和取值范围，再决定如何修改。当前告警用于审查，不作为全仓合并门槛。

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
