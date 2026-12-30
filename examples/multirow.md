@import tables
@article
@page 595 842 50 1 12
@page 280 420 24 1 11

# Multirow controls

The span labels use an explicit width, a vertical position, a colour, a strut and a delimiter. The second table is long enough to break across pages, and each merged group stays together.

@table #spans Span controls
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

@table #pages Paged spans
  widths: *,*,*
  head: Group | Step | Value
  firsthead: Group | Step | Value
  Group | Step | Value
  \multirow[t]{2}{60pt}{Alpha group} | A1 | 11
  ^ | A2 | 12
  Beta | B1 | 13
  Beta | B2 | 14
  \multirow[b]{2}{*}{Gamma} | C1 | 15
  ^ | C2 | 16
  Delta | D1 | 17
  Delta | D2 | 18
  \multirow[c]{2}{60pt}{Epsilon} | E1 | 19
  ^ | E2 | 20
  Zeta | F1 | 21
  Zeta | F2 | 22
  \multirow[t]{2}{*}{Eta} | G1 | 23
  ^ | G2 | 24
  Theta | H1 | 25
  Theta | H2 | 26
  \multirow[b]{2}{60pt}{Iota group} | I1 | 27
  ^ | I2 | 28
  Kappa | J1 | 29
  Kappa | J2 | 30
