# TyPiSet host grammar

[简体中文](PARSER.zh-CN.md) · [Markdown](MARKDOWN.md) · [Documentation](README.md)

This excerpt describes generic directive headers. The author-facing language, including JS package extension, is specified in [Markdown](MARKDOWN.md). Letters and digits in names are ASCII. Leading indentation and trailing horizontal space are omitted below. A Word ends at horizontal space or an equals sign. Quoted values use matching single or double quotes. Each package defines its own Arguments, body language and inline forms.

The [C++ host parser](../src/host_grammar.hpp) handles directives, options, tags and math delimiters. Packages own their semantics and configuration.

Expressions use [dynamic recursive descent](NATIVE_SYNTAX.md).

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

Imports precede content. The five page fields are width, height, margin, column count and size. Each must fit a signed 32-bit integer and pass layout validation. Duplicate option keys fail.

A body under a command starts two spaces or one tab beyond its indentation. A fenced body keeps its whitespace. Close it with the same indentation as the opener. A deeper closing marker is literal. A document command consumes the remaining lines.

Block tags must balance. Inline tags can be siblings on one line. Nested inline tags are rejected. Quote attribute values, including those containing `>`. Use `<ref target="id"/>` for a reference. A pipe table needs a separator cell of contiguous dashes per column.

## Diagnostics and limits

Input is UTF-8 with optional BOM. LF, CRLF and CR normalize to LF. C0 controls other than line endings and tabs are rejected. Source limits are 16 MiB and 200,000 lines. XML nesting and TeX group depth are capped at 64. A table has at most 16 columns.

Header diagnostics count lines and columns from one. JavaScript columns count UTF-16 code units. An expanded line number refers to the stream after package expansion. These checks do not guarantee safe execution of arbitrary package code. See [parser tests](../tests/parser.cpp).
