@import tables
@article
@page 700 900 50 1 12
@page 420 520 28 1 11

# Tables coverage

@table #booktabs Ruled widths and trim
  Item | Base | New
  Alpha | 12 | 9
  \toprule[1.5]
  Beta | 8 | 7
  \cmidrule(lr){2-3}
  Gamma | 6 | 5
  \midrule[0.8]
  Delta | 4 | 3

@table #stretch Stretch columns
  width: 90%
  columns: lXr
  widths: l,X,r
  Name | Stretching detail that must wrap inside the flexible column | N
  Alpha | This sentence is long enough to wrap when the stretch column shares the target width. | 1
  Beta | Another wrapping sentence for the same stretch track. | 2

@table #types Extra column types
  columns: lCR
  widths: l,C,R
  Item | Centre | Right
  A | mid | 12
  B | mid | 7

@table #anum Numeric paragraph columns
  widths: l,A[1],r
  columns: lJr
  Topic | Justified paragraph column with enough words to wrap | N
  Alpha | This justified cell uses the A column type with one paragraph unit. | 1

@table #notes Cell footnotes
  note n1: Illustrative milliseconds.
  note n2: Second note.
  Run | Value
  A[^n1] | 12
  B[^n2] | 9

@table #span Spanning cell
  Group | Value | Note
  Shared | > | first
  Other | 3 | third

@table #long Continued feet
  continued: Run values (continued)
  width: 90%
  firsthead: Run | Value
  head: Run | Continued
  foot: continued |
  lastfoot: end |
  Run | Value
  Span | >
  R01 | 11
  R02 | 12
  R03 | 13
  R04 | 14
  R05 | 15
  R06 | 16
  R07 | 17
  R08 | 18
  R09 | 19
  R10 | 20
  R11 | 21
  R12 | 22
  R13 | 23
  R14 | 24
  R15 | 25
  R16 | 26
  R17 | 27
  R18 | 28
  R19 | 29
  R20 | 30
  R21 | 31
  R22 | 32

@table #multi Multirow controls
  widths: *,*,*
  Item | Value | Note
  \multirow[t]{2}{70pt}{Top label wraps inside seventy points} | 1 | first
  ^ | 2 | second
  \multirow[b]{2}{*}{Bottom label} | 3 | third
  ^ | 4 | fourth
  \color{#1f4e79}\multirow[c]{2}{80pt}{Centred colour} | 5 | fifth
  ^ | 6 | sixth
  \bigstrut Normal strut row | 7 | seventh
  \bigdelim{2}{Brace group} | 8 | eighth
  ^ | 9 | ninth
  Tall wrapped entry that needs two lines of text | 10 | tenth
