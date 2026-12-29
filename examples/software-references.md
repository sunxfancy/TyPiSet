@article
# Citing Software Alongside a Paper
@author Methods Notes

## What to record

A reproducible parser experiment needs both the [tokenization rules](https://github.com/elite-lang/Lex) and the [grammar](https://github.com/elite-lang/LR_Scanner). Record the lexer and parser generator separately in the artifact inventory [@tools]. Include the exact revision of each tool when reporting a run.[^build]

## Reproduction notes

State the compiler version, the command line and the input corpus. For each generated source file, identify the input specification and the tool that consumed it. The distinction between a program and the explanation intended for its readers also matters when documenting generated code [@knuth].

[^build]: Record how you built the [lexer](https://github.com/elite-lang/Lex) and [parser generator](https://github.com/elite-lang/LR_Scanner).

@ref tools Elite language tools. Lexer generator https://github.com/elite-lang/Lex and parser generator https://github.com/elite-lang/LR_Scanner.
@ref knuth D. E. Knuth. Literate Programming. The Computer Journal 27(2), 97-111, 1984. https://doi.org/10.1093/comjnl/27.2.97.
