# TyPiSet 宿主文法

[English](PARSER.md) · [Markdown](MARKDOWN.zh-CN.md) · [文档目录](README.zh-CN.md)

以下是通用指令头的部分文法。面向作者的完整语言（含 JS 包扩展）见 [Markdown](MARKDOWN.zh-CN.md)。名称中的字母和数字使用 ASCII。为便于阅读，省略行首缩进和行尾水平空白。Word 遇水平空白或等号结束。Quoted 使用配对的单引号或双引号。Arguments、正文语言和行内写法由各领域包定义。

宿主指令、选项、标签和数学分隔符由 [C++ 解析器](../src/host_grammar.hpp) 处理。领域包保留自己的语义和配置。

表达式使用[动态递归下降](NATIVE_SYNTAX.zh-CN.md)。

~~~ebnf
H       = " " | TAB
S       = H, { H }
Name    = Lower, { Lower | Upper | Digit | "_" | "-" }
Command = Name, [ ".", Name ]
UInt    = Digit, { Digit }
Import  = "@import", S, Name, [ S, "as", S, Name ]
Article = "@article", [ S, "zh-CN" ]
Page    = "@page", S, UInt, S, UInt, S, UInt, S, UInt, S, UInt
Set     = "@set", S, Command, S, Option, { S, Option }
Option  = Lower, { Lower }, { H }, "=", { H }, ( Word | Quoted )
Fence   = ":::", { H }, Command, [ S, Arguments ]
End     = ":::"
~~~

~~~text
@article
@page 595 842 48 1 12
@set theorem label = "Main Result" scope = document
~~~

导入必须放在正文之前。页面的五个字段依次表示宽度、高度、边距、栏数和字号。每个值都必须在有符号 32 位整数范围内，并通过排版参数校验。同一条设置中不允许重复键。

缩进式命令体比命令多两个空格或一个制表符。围栏内保留原始空白，结束标记应与起始标记使用相同的缩进。缩进更深的结束标记按原文保留。文档级命令读取剩余所有行。

块标签必须配对。行内标签允许在同一行并列，不允许嵌套。属性值使用引号包围，其中可以包含 `>`。引用写作 `<ref target="id"/>`。管道表格的分隔行每一列都要有连续的横线。

## 诊断与限制

输入采用 UTF-8，可带 BOM。LF、CRLF 和 CR 统一为 LF。除换行和制表符外，拒绝其他 C0 控制字符。源文档上限为 16 MiB、20 万行。XML 嵌套和 TeX 花括号分组深度上限均为 64。表格最多 16 列。

指令头诊断的行号和列号从 1 开始。JavaScript 列号按 UTF-16 代码单元计数。报错中的 expanded line 指领域包展开后的行号。这些检查无法保证任意第三方包代码的执行安全。参见[解析测试](../tests/parser.cpp)。
