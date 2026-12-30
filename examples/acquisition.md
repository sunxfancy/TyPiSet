@import sequence
@import circuit
@import gantt
@import plot
@article
# A Short Acquisition Protocol
@author Engineering Notes

## Source and switch
[#source] drives the rail through a current source. The switch stays closed while the sample is taken.

@circuit #source Current drive
  Vin -- I1 2A -- Vout
  Vout -- S1 closed -- GND

## Optional cache hit
[#lookup] draws an optional fragment around the cache reply.

@sequence #lookup Cached read
  Client => Resolver: fetch
  opt hit
  Resolver -> Cache: get
  Cache --> Resolver: value
  end
  return: value

## Clocked bus
[#bus] uses a clock trace and labelled data cells.

@timing #bus Nibble transfer
  CLK:  C C C C
  DATA: =A0= =A1= =ZZ= =FF=

## Review window
[#plan] groups the review tasks and marks the draft as partly complete.

@gantt #plan Review window
  group Review
  Draft: 3d progress 40
  Edit: 2d after Draft

## Axis labels
[#trace] names both axes.

@plot #trace Ramp
  xlabel: time
  ylabel: gain
  x: 0..4
  x
