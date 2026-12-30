@import circuit
@import sequence
@article
# Parts, Calls and Timing Slots
@author Engineering Notes

## Labelled stage
[#stage] places a resistor with voltage and current labels, then a potentiometer to ground.

@circuit #stage American input
  style american
  Vin -- R1 10k v=Vin i=Iin -- Vout
  Vout -- pot P1 10k -- GND
  Vin -- battery B1 9V -- GND

## Placed devices
[#devices] places a transistor and wires its pins through resistors. The AND gate and seven-segment digit sit beside that stage.

@circuit #devices Mixed symbols
  place npn Q1 at 150 110 l=Q1
  Q1.b -- R1 10k -- IN
  Q1.c -- R2 1k -- VCC
  Q1.e -- GND
  place and G1 at 270 64 l=G1
  G1.a -- IN
  G1.b -- IN
  G1.y -- OUT
  place sevenseg DS1 at 330 128 8
  DS1.in -- OUT
  DS1.out -- DIG

## Nested request
[#call] declares a thread and an instance, then draws a delayed reply inside nested fragments.

@sequence #call Cached refresh
  instance Client
  thread Cache
  spacing 120
  Client => Cache: fetch
  time t0
  opt hit
  loop wait
  Cache ~> Client: later
  end
  end
  return: value

## Expanded traces
[#wave] uses unknown data, toggles, repeats, half-width slots and a clock arrow.

@timing #wave Nibble clock
  arrows
  CLK: 4C
  DAT: U T =A5= G
  AUX: 4{hl}
