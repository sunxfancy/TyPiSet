@import circuit
@article
# Circuit Catalogue Families
@author Engineering Notes

Each figure places one catalogue family so the symbol can be checked on its own.

@circuit #gnd Grounds
  IN -- R1 1k -- MID
  MID -- R2 1k -- OUT
  IN -- GND
  MID -- SGND
  OUT -- PGND


@circuit #supply Supplies
  IN -- R1 1k -- MID
  MID -- R2 1k -- OUT
  IN -- VCC
  MID -- VDD
  MID -- VSS
  OUT -- VEE

@circuit #resist European resistors
  style european
  IN -- R1 1k -- OUT
  OUT -- pot P1 10k -- GND

@circuit #resistus American resistors
  style american
  IN -- R1 1k -- OUT
  OUT -- pot P1 10k -- GND

@circuit #size Large bipoles
  size large
  IN -- R1 10k -- OUT

@circuit #sizesmall Small bipoles
  size small
  A -- R2 1k -- B

@circuit #caps Capacitor variants
  IN -- C1 100n -- OUT
  IN -- cpol C2 10u -- GND
  OUT -- cvar C3 20p -- GND

@circuit #coils Inductor variants
  IN -- L1 1m -- OUT
  OUT -- lvar L2 10u -- GND

@circuit #diode Diode variants
  IN -- D1 Si -- OUT
  IN -- zener D2 5V -- GND
  OUT -- schottky D3 -- GND

@circuit #diode2 More diode variants
  IN -- led D4 -- OUT
  IN -- tunnel D5 -- GND
  OUT -- varicap D6 -- GND

@circuit #mirror Mirror and reverse
  IN -- zener D1 5V -- OUT
  IN -- mirror zener D2 5V -- GND
  OUT -- reverse zener D3 5V -- GND

@circuit #source Sources
  IN -- battery B1 9V -- OUT
  IN -- V1 5V -- GND
  OUT -- I1 2A -- GND

@circuit #sourceac AC sources
  IN -- sine VS1 -- OUT
  OUT -- square VS2 -- GND

@circuit #meter Instruments
  IN -- ammeter A1 -- OUT
  OUT -- voltmeter VM1 -- GND

@circuit #mech Mechanical analogies
  IN -- spring K1 -- OUT
  OUT -- damper B1 -- GND

@circuit #misc Miscellaneous bipoles
  IN -- lamp L1 -- OUT
  OUT -- fuse F1 -- GND

@circuit #bus Bus
  A -- R1 1k -- B
  bus DATA 8 from A to B

@circuit #cross Crossing
  IN -- R1 1k -- OUT
  cross 120 56

@circuit #arrow Arrows
  IN -- currarrow I1 -- OUT
  OUT -- voltarrow VE -- GND

@circuit #term Terminals
  IN -- terminal T1 -- OUT
  OUT -- ocirc T2 -- GND

@circuit #conn Connectors
  IN -- connector J1 -- OUT

@circuit #block Blocks
  IN -- adc U1 -- OUT
  OUT -- dac U2 -- GND

@circuit #tran Transistor
  place npn Q1 at 200 110 l=Q1
  Q1.b -- R1 10k -- IN
  Q1.c -- R2 1k -- VCC
  Q1.e -- GND

@circuit #tube Tube
  place triode V1 at 140 100 l=V1
  place pentode V2 at 260 100 l=V2
  V1.a -- R1 10k -- VCC
  V1.k -- GND
  V2.a -- R2 4k -- VCC
  V2.k -- GND

@circuit #rf RF
  IN -- antenna E1 -- GND

@circuit #em Electromechanical
  IN -- motor M1 -- OUT

@circuit #xfmr Transformer
  place transformer T1 at 200 100 l=T1
  T1.p1 -- IN
  T1.p2 -- GND
  T1.s1 -- OUT
  T1.s2 -- GND

@circuit #amp Amplifier
  place opamp U1 at 200 100 l=U1
  U1.+ -- IN
  U1.- -- GND
  U1.out -- OUT

@circuit #sw Switch
  IN -- S1 push -- OUT
  OUT -- S2 toggle -- GND

@circuit #gate Logic gate
  place and G1 at 110 90 l=G1
  place or G2 at 290 90 l=G2
  G1.a -- IN
  G1.b -- A
  G1.y -- MID
  G2.a -- MID
  G2.b -- B
  G2.y -- OUT

@circuit #ff Flip-flop
  place dff U1 at 200 100 l=U1
  U1.d -- IN
  U1.clk -- CLK
  U1.q -- OUT

@circuit #mux Mux
  place mux MX1 at 200 100 l=MX1
  MX1.a -- IN
  MX1.b -- A
  MX1.s -- SEL
  MX1.y -- OUT

@circuit #chip Chip
  place chip U1 at 200 100 74HC00
  U1.p1 -- IN
  U1.p2 -- A
  U1.p3 -- OUT
  U1.p4 -- B

@circuit #seg Seven segment
  place sevenseg DS1 at 200 100 8
  DS1.in -- IN
  DS1.out -- OUT

@circuit #sub Subcircuit
  sub Bias
  IN -- R2 2k -- OUT
  OUT -- C1 100n -- GND
  end

@circuit #label Labels voltage and current
  style american
  Vin -- R1 10k v=Vin i=Iin -- Vout
  Vout -- pot P1 10k -- GND
