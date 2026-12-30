# 转换测试

[English](CONVERT.md) · [文档目录](README.zh-CN.md) · [中间结构](IR.zh-CN.md) · [级联](CASCADE.zh-CN.md)

转换用例放在 [`tests/convert`](../tests/convert)。每个文件可以写很多对。单独一行的 `<<<` 开始输入，单独一行的 `>>>` 开始期望输出。下一个 `<<<` 开始下一对。

~~~text
# 可选注释
<<<
# Title
Hello.
>>>
<document>
  <h1>Title</h1>
  <p>Hello.</p>
</document>
~~~

文件名主干决定转换种类。`xml` 调用 `compile_ir()`，导出元素树，并附上表格和独立公式所用的阅读顺序流。`sass` 与 `scss` 用 `compile_css()` 展开样式表。`style` 解析页面配置和剩余 CSS。`pdf` 完成编译和排版，在确认 PDF 头存在且字节稳定后写出页面快照。

第一个 `<<<` 之前可以写 `target`、`style`、`css`、`script`、`root`、`syntax` 或 `module`。`module` 把一份或多份样式文件复制到临时 Sass 输入旁边，供 `@use` 解析。期望输出若以 `! ` 开头，则要求这次转换失败，并匹配该诊断。

`typiset_tests` 会跑遍 `tests/convert/*.txt`。设置 `TYPISET_UPDATE_CONVERT=1` 可按当前编译器重写期望输出。

~~~sh
TYPISET_UPDATE_CONVERT=1 ./build/typiset_tests
~~~
