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

## Instances and threads

@sequence #kinds Named parties
  instance Client
  thread Cache
  Client -> Cache: ping
  Cache --> Client: pong

## Calls, returns and self messages

@sequence #call Cached refresh
  Client => Cache: fetch
  Cache => Cache: parse
  return: key
  Cache ~> Client: later
  return: value

## Fragments

@sequence #frag Choice and abort
  alt hit
  Cache -> Client: value
  else miss
  Cache -> Client: empty
  end
  critical store
  Client -> Cache: write
  end
  break stop
  Client -> Cache: halt
  end
  neg denied
  Cache -> Client: reject
  end
  opt extra
  Cache -> Client: note
  end
  loop retry
  Client -> Cache: again
  end

## Spacing range

Spacing 90 keeps the pair close. Spacing 120 sets them farther apart.

@sequence #near Close pair
  spacing 90
  Client -> Cache: ping
  Cache --> Client: pong

@sequence #far Wide pair
  spacing 120
  Client -> Cache: ping
  Cache --> Client: pong

## Further fragments

@sequence #more Sequence, strict, assert and ref
  seq order
  Client -> Cache: first
  end
  strict once
  Client -> Cache: second
  end
  assert ok
  Cache -> Client: third
  end
  ref other
  Client -> Cache: again
  end

## Six participants

The chart below uses spacing 56 and bias C 8. The C header prints C +8 and sits to the right of the unbiased step.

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

U is the unknown data cell, with crossing ends and the letter U. T is a toggle tick.

@timing #cells Distinct cells
  DAT: D U T M
  AUX: G S 0 1
  BUS: 0 ? 1 0

@timing #half Half slots and data labels
  arrows
  CLK: 4C
  DAT: =A5= =B2= hlhl
  AUX: hlhl hlhl

@timing #either Either transitions
  uncertain
  SIG: 0?1?
  REF: 01M0

@timing #rep Repeat groups and meta
  meta P HL
  CLK: 4C
  WAV: 2{HL}
  META: PP
  mark WAV 1 peak
  overlay WAV: LLHH

@timing #nogrid Hidden slot grid
  nogrid
  CLK: 0101
  DAT: 1010

@timing #wide Fractional slot width
  CLK: 3.2H 0.8L
  DAT: 1.6H 2.4L

The strobe sits in the surrounding sentence.

@timing The controller samples [01XZ] before the next cycle.

## Notes

@sequence #note Lifeline note
  Client -> Cache: ping
  note Cache: hit
  Cache --> Client: pong

## Lost and found

@sequence #lost Lost and found messages
  Client ->! : drop
  !-> Cache : arrive
  Cache --> Client: seen

## Earlier level and outside call

Level -1 moves the next message earlier. The call from outside arrives with no caller header.

@sequence #earlier Earlier level
  Client -> Cache: one
  level -1
  Cache -> Client: two
  Client -> Cache: three

@sequence #outside Call from outside
  instance Cache
  !=> Cache: boot
  return: ready
