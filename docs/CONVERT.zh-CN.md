# 转换测试

[English](CONVERT.md) · [文档目录](README.zh-CN.md) · [中间结构](IR.zh-CN.md) · [级联](CASCADE.zh-CN.md)

转换用例放在 [`tests/convert`](../tests/convert)。每个文件可以写很多对。单独一行的 `<<<` 开始一段输入，单独一行的 `>>>` 开始期望输出。`>>>` 之前若再出现 `<<<`，就是下一段输入，例如样式表或 `@use` 模块。输出之后的下一个 `<<<` 开始下一对。

~~~text
# 可选注释
<<<
## Introduction {#intro}
First paragraph.
<<<
p { font-size: 12pt; }
>>>
page 1 595x842
36 57 21 mono Introduction
~~~

文件名主干决定转换种类。`xml` 调用 `compile_ir()`，导出元素树，并附上表格和独立公式所用的阅读顺序流。`sass` 与 `scss` 用 `compile_css()` 展开样式表。`style` 解析页面配置和剩余 CSS。`pdf` 完成编译和排版，在确认 PDF 头存在且字节稳定后写出页面快照。

第一个 `<<<` 之前可以写 `target`、`script`、`root` 或 `syntax`。样式表写在 `<<<` 输入里，不写在文件头。转换用例不得读取 `examples/`；以后若需要外部文件，放在 `tests/` 下。期望输出若以 `! ` 开头，则要求这次转换失败，并匹配该诊断。

`typiset_tests` 会跑遍 `tests/convert/*.txt`。设置 `TYPISET_UPDATE_CONVERT=1` 可按当前编译器重写期望输出。

~~~sh
TYPISET_UPDATE_CONVERT=1 ./build/typiset_tests
~~~
