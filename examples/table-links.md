@import tables
@article
# From Input to Syntax Trees
@author Methods Notes
@abstract A small index connects two implementation stages to their source repositories and to the checks described below.

## Implementation {#implementation}

| Stage | Repository | Checks |
| :--- | :--- | ---: |
| Tokenization | [Lex](https://github.com/elite-lang/Lex) | [§tokens] |
| Parsing | [LR Scanner](https://github.com/elite-lang/LR_Scanner) | [§syntax] |

@table #checks Reading guide
  Task | Context
  Inspect a token | [Token stream](#tokens)
  Inspect a tree | [Syntax tree](#syntax)

## Token stream {#tokens}

Record each token with its original input range. Keep the spelling available for diagnostics, even when two spellings denote the same value.

## Syntax tree {#syntax}

Use the ranges from [§tokens] to report an unexpected token. See [#checks] for the two inspection tasks and [implementation](#implementation) for the repositories.
