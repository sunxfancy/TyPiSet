@import circuit
@article
# Circuit Catalogue Families
@author Engineering Notes

Each figure places one catalogue family so the symbol can be checked on its own.

@circuit #gnd Grounds and supplies
  IN -- R1 1k -- OUT
  OUT -- GND
  OUT -- VCC

@circuit #resist Resistive bipoles
  style american
  IN -- pot P1 10k -- OUT
  OUT -- GND

@circuit #diode Diode variants
  IN -- zener D1 5V -- OUT

@circuit #source Sources
  IN -- battery B1 9V -- OUT

@circuit #meter Instruments
  IN -- ammeter A1 -- OUT

@circuit #mech Mechanical analogies
  IN -- spring K1 -- OUT

@circuit #misc Miscellaneous bipoles
  IN -- lamp L1 -- OUT

@circuit #bus Bus
  A -- R1 1k -- B
  bus DATA 8 from A to B

@circuit #cross Crossing
  IN -- R1 1k -- OUT
  cross 120 56

@circuit #arrow Arrows
  IN -- currarrow I1 -- OUT

@circuit #term Terminals and connectors
  IN -- connector J1 -- OUT

@circuit #block Blocks
  IN -- adc U1 -- OUT

@circuit #tran Transistor
  place npn Q1 at 200 110 l=Q1
  Q1.b -- R1 10k -- IN
  Q1.c -- R2 1k -- VCC
  Q1.e -- GND

@circuit #tube Tube
  place triode V1 at 140 100 l=V1
  place pentode V2 at 260 100 l=V2

@circuit #rf RF
  IN -- antenna E1 -- GND

@circuit #em Electromechanical
  IN -- motor M1 -- OUT

@circuit #xfmr Transformer
  place transformer T1 at 200 100 l=T1

@circuit #amp Amplifier
  place opamp U1 at 200 100 l=U1

@circuit #sw Switch
  IN -- S1 push -- OUT

@circuit #gate Logic gate
  place and G1 at 140 90 l=G1
  place or G2 at 260 90 l=G2

@circuit #ff Flip-flop
  place dff U1 at 200 100 l=U1

@circuit #mux Mux
  place mux MX1 at 200 100 l=MX1

@circuit #chip Chip
  place chip U1 at 200 100 74HC00

@circuit #seg Seven segment
  place sevenseg DS1 at 200 100 8
