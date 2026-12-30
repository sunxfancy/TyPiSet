# 构建维护指南

[English](README.md) · [构建命令](../README.zh-CN.md)

从 [CMakeLists.txt](../CMakeLists.txt) 开始看。完整版命令行程序链接编译器，编译器公开依赖排版引擎。启用 `-DTYPISET_READER_ONLY=ON` 后，命令行程序直接链接引擎，跳过编译器和测试。若需要完整版但无需测试，使用 `-DBUILD_TESTING=OFF`，此时也会跳过 ZeroErr。

| 要做的改动 | 修改位置 |
|---|---|
| 添加 C++ 文件或调整目标依赖的可见性 | [CMakeLists.txt](../CMakeLists.txt) |
| 更新依赖地址、校验值或平台兼容处理 | [Dependencies.cmake](Dependencies.cmake) |
| 调整内置 MicroTeX 和 LibSass 的 C++17 构建 | [Native.cmake](Native.cmake) |
| 注册 ES 模块包或嵌入数学字体 | [Resources.cmake](Resources.cmake) |
| 增加流水线测试或文档测试 | [Tests.cmake](Tests.cmake) |

共享依赖放在阅读器模式的提前返回之前，编译器专用依赖放在之后，测试依赖放在测试开关内。每个 `.mjs` 模块单独嵌入并按名称加载。修改原始资源即可，生成的头文件由 CMake 更新。

## 文档测试

```cmake
typiset_test_document(methods 280x540 --style "${sample}/methods.scss")
```

这行配置注册一次编译和两次导出，纸面尺寸固定为 595×842，窄屏尺寸为 280×540。窄屏尺寸后面的参数传给编译命令。CTest 继续将产物写到构建根目录，供 CI 比较。若存在 `tests/golden/<stem>.txt` 且能找到 Python 3，CTest 还会用 [tests/pdf_extract.py](../tests/pdf_extract.py) 提取该 PDF 并比较全文。若要加入公开示例集，也请更新[示例脚本](../examples/render.cmake)。

[`tests/convert`](../tests/convert) 中的转换用例以 `<<<` 表示输入、`>>>` 表示期望输出。多出来的 `<<<` 用来提供样式表。这些用例不得读取 `examples/`。详见[转换测试](../docs/CONVERT.zh-CN.md)。设置 `TYPISET_UPDATE_CONVERT=1` 可重写这些期望输出。

可用[字体下载脚本](../tests/fonts.cmake)准备可选测试。`TYPISET_TEST_FONT` 接受文件路径，`TYPISET_CFF_FONTS` 和 `TYPISET_SCRIPT_FONTS` 接受目录路径。配置阶段会先解析这些路径，再交给 CTest。

缺少 PyMuPDF、pikepdf 或 pypdfium2 时，对应的 Python 检查会跳过。传入 `-DTYPISET_REQUIRE_PYTHON_TESTS=ON` 后改为失败，并用 `-DPython3_EXECUTABLE=` 指定装有这些包的解释器。`-DTYPISET_REQUIRE_PINYIN=ON` 会在无法使用 ICU 拼音排序时让配置失败。CI 在 Windows、macOS 和 Linux 上都启用这两项要求。
