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
[#devices] uses node-style parts. Each symbol can be labelled without a full wire list.

@circuit #devices Mixed symbols
  place npn Q1 at 90 80 l=Q1
  place and G1 at 190 80 l=G1
  place opamp U1 at 290 80 l=U1
  place sevenseg DS1 at 360 80 8

## Nested request
[#call] declares a thread and an instance, then draws a delayed reply inside nested fragments.

@sequence #call Cached refresh
  instance Client
  thread Cache
  spacing 90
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
