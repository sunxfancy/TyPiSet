@import sequence
@article
# Bus Turnaround
@author Hardware Notes

## Shared data line

In [#bus], the first driver releases the bus before the second driver takes over. The center line denotes high impedance (Z). Crosses mark unknown data (X).

@timing #bus Break before make
  Clock:  0101 0101 0101
  Grant A: 1111 0000 0000
  Grant B: 0000 0011 1111
  Data:    X101 ZZX0 1010

## Contention

When both drivers are enabled, the resolved value may be unknown. The final two slots show the idle bus.

@timing #collision Overlapping grants
  Grant A: 1111 1100 0000
  Grant B: 0000 1111 1100
  Data:    0110 XX10 01ZZ

## Named data window

@timing #window Address and data
  ADDR:  =A5=  =B2=  =C3=  =D4=
  DATA:  Z  =RD=  =WR=  Z
