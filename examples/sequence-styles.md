@import sequence
@article
# Sequence Styles and Timing Marks
@author Engineering Notes

## Participant styles

@sequence #boxed Boxed parties
  style boxed
  Client -> Cache: ping
  Cache --> Client: pong

@sequence #plain Plain parties
  style plain
  Client -> Cache: ping
  Cache --> Client: pong

@sequence #open Open parties
  style open
  Client -> Cache: ping
  Cache --> Client: pong

## Six participants

@sequence #six Six parties
  instance A
  instance B
  instance C
  instance D
  instance E
  instance F
  spacing 56
  bias C 8
  A -> B: one
  B -> C: two
  time t0
  level 1
  C -> D: three
  D -> E: four
  E -> F: five
  par both
  F -> A: left
  and
  F -> B: right
  end

## Timing symbols

@timing #cells Distinct cells
  DAT: D U T M
  AUX: G S 0 1
  BUS: 0 ? 1 0

@timing #rep Repeat groups and meta
  meta P HL
  CLK: 4C
  WAV: 2{HL}
  META: PP
  mark WAV 1 peak
  overlay WAV: LLHH

The strobe sits in the surrounding sentence.

@timing The controller samples [01XZ] before the next cycle.
