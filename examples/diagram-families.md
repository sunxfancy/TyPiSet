@import circuit
@article
# Circuit Catalogue Families
@author Engineering Notes

Each figure places one catalogue family so the symbol can be checked on its own.

@circuit #gnd Grounds
  IN -- R1 1k -- MID -- R2 1k -- OUT
  IN -- GND
  MID -- SGND
  OUT -- CGND

@circuit #gnd2 Protective and noiseless grounds
  IN -- R3 1k -- OUT
  IN -- PGND
  OUT -- NGND

@circuit #gnd3 Reference and European grounds
  IN -- R5 1k -- A -- R6 1k -- OUT
  IN -- TLGND
  A -- RGND
  OUT -- EGND

@circuit #gnd4 Second European ground
  IN -- R7 1k -- OUT
  OUT -- EGND2

@circuit #supply Supplies
  IN -- R1 1k -- A -- R2 1k -- B -- R3 1k -- OUT
  IN -- VCC
  A -- VDD
  B -- VSS
  OUT -- VEE

@circuit #resist European resistors
  style european
  IN -- R1 1k -- OUT
  OUT -- pot P1 10k -- GND

@circuit #rheo Rheostat
  style european
  IN -- rheostat RH1 -- OUT

@circuit #varistor Varistor
  style european
  IN -- varistor RV1 -- OUT

@circuit #therm Thermistor
  style european
  IN -- thermistor RT1 -- OUT

@circuit #photores Photoresistor
  style european
  IN -- photoR LDR1 -- OUT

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

@circuit #caps2 Cute capacitor
  IN -- ccute C4 47n -- OUT

@circuit #coils Inductor variants
  style american
  IN -- L1 1m -- OUT
  OUT -- lvar L2 10u -- GND

@circuit #coilseu European inductor
  style european
  IN -- L3 2m -- OUT

@circuit #diode Diode variants
  IN -- D1 Si -- OUT
  IN -- zener D2 5V -- GND
  OUT -- schottky D3 -- GND

@circuit #diode2 More diode variants
  IN -- led D4 -- OUT
  IN -- tunnel D5 -- GND
  OUT -- varicap D6 -- GND

@circuit #diode3 Photo and TVS diodes
  IN -- photoD D7 -- OUT
  OUT -- tvs D8 -- GND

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

@circuit #sourcectl Controlled sources
  IN -- cvsource E1 -- OUT
  OUT -- cisource G1 -- GND

@circuit #meter Instruments
  IN -- ammeter A1 -- OUT
  OUT -- voltmeter VM1 -- GND

@circuit #meter2 More instruments
  IN -- ohmmeter OM1 -- OUT
  OUT -- wattmeter WM1 -- GND

@circuit #mech Mechanical analogies
  IN -- spring K1 -- MID -- damper B1 -- OUT
  OUT -- mass M1 -- GND

@circuit #misc Miscellaneous bipoles
  IN -- lamp L1 -- OUT
  OUT -- fuse F1 -- GND

@circuit #sound Speaker and microphone
  IN -- speaker SP1 -- OUT
  OUT -- mic MK1 -- GND

@circuit #sound2 Crystal and buzzer
  IN -- crystal Y1 -- OUT
  OUT -- buzzer BZ1 -- GND

@circuit #bus Bus
  A -- B
  bus DATA 8 from A to B

@circuit #cross Crossing
  IN -- R1 1k -- OUT
  cross jump 96 56
  cross plain 236 56

@circuit #arrow Arrows
  IN -- currarrow I1 -- OUT
  OUT -- voltarrow VE -- GND

@circuit #term Terminals
  IN -- terminal T1 -- MID -- circ T3 -- OUT
  OUT -- ocirc T2 -- GND

@circuit #conn Connectors
  IN -- connector J1 -- OUT

@circuit #block Blocks
  IN -- adc U1 -- MID -- dac U2 -- OUT
  OUT -- filter F1 -- GND

@circuit #block2 More blocks
  IN -- mixer MX1 -- OUT
  OUT -- oscillator OSC1 -- GND

@circuit #block3 Generic block
  IN -- block H1 amp -- OUT

@circuit #tran NPN transistor
  place npn Q1 at 180 110 l=Q1
  Q1.b -- R1 10k -- IN
  Q1.c -- R2 1k -- VCC
  Q1.e -- GND

@circuit #tranp PNP transistor
  place pnp Q2 at 180 110 l=Q2
  Q2.b -- R3 10k -- IN
  Q2.c -- VCC
  Q2.e -- GND

@circuit #fet NMOS and PMOS
  place nmos M1 at 120 100 l=M1
  place pmos M2 at 260 100 l=M2
  M1.g -- IN
  M1.d -- VCC
  M1.s -- GND
  M2.g -- A
  M2.d -- VCC
  M2.s -- GND

@circuit #jfet NJFET and PJFET
  place njfet J1 at 120 100 l=J1
  place pjfet J2 at 260 100 l=J2
  J1.g -- IN
  J1.d -- VCC
  J1.s -- GND
  J2.g -- A
  J2.d -- VCC
  J2.s -- GND

@circuit #tube Tube
  place triode V1 at 140 110 l=V1
  place pentode V2 at 270 110 l=V2
  V1.a -- R1 10k -- VCC
  V1.k -- GND
  V1.g -- IN
  V2.a -- R2 4k -- VCC
  V2.k -- GND
  V2.g -- A

@circuit #rf RF
  IN -- antenna E1 -- GND

@circuit #rf2 RF blocks
  IN -- mixer MX1 -- OUT
  OUT -- oscillator OSC1 -- GND

@circuit #em Electromechanical
  IN -- motor M1 -- OUT
  OUT -- generator G1 -- GND

@circuit #relay Relay
  place relay K1 at 200 100 l=K1
  K1.coil -- IN
  K1.a -- OUT
  K1.b -- GND

@circuit #xfmr Transformer
  place transformer T1 at 200 100 l=T1
  T1.p1 -- IN
  T1.p2 -- GND
  T1.s1 -- OUT
  T1.s2 -- GND

@circuit #amp Amplifier
  place opamp U1 at 140 100 l=U1
  place amp U2 at 280 100 l=U2
  U1.+ -- IN
  U1.- -- GND
  U1.out -- MID
  U2.+ -- MID
  U2.- -- GND
  U2.out -- OUT

@circuit #sw Switch
  IN -- S1 push -- MID -- S2 toggle -- OUT
  OUT -- S3 spdt -- GND

@circuit #sw2 Open and closed switches
  IN -- S4 open -- OUT
  OUT -- S5 closed -- GND

@circuit #gate AND and OR gates
  place and G1 at 110 80 l=G1
  place or G2 at 270 80 l=G2
  G1.a -- IN
  G1.b -- A
  G1.y -- MID
  G2.a -- MID
  G2.b -- B
  G2.y -- OUT

@circuit #gate2 NAND NOR and XOR
  place nand G3 at 90 80 l=G3
  place nor G4 at 220 80 l=G4
  place xor G5 at 300 80 l=G5
  G3.a -- IN
  G3.b -- A
  G3.y -- N1
  G4.a -- N1
  G4.b -- B
  G4.y -- N2
  G5.a -- N2
  G5.b -- C
  G5.y -- OUT

@circuit #gate3 XNOR NOT and buffer
  place xnor G6 at 100 80 l=G6
  place not G7 at 230 80 l=G7
  place buffer G8 at 290 80 l=G8
  G6.a -- IN
  G6.b -- A
  G6.y -- N1
  G7.in -- N1
  G7.out -- N2
  G8.in -- N2
  G8.out -- OUT

@circuit #ff Flip-flop
  place dff U1 at 90 90 l=DFF
  place tff U2 at 200 90 l=TFF
  place latch U3 at 310 90 l=LAT
  U1.d -- IN
  U1.clk -- CLK
  U1.q -- N1
  U2.d -- N1
  U2.clk -- CLK
  U2.q -- N2
  U3.d -- N2
  U3.clk -- CLK
  U3.q -- OUT

@circuit #ff2 JK and SR flip-flops
  place jkff U4 at 120 100 l=JK
  place srff U5 at 270 100 l=SR
  U4.j -- J
  U4.k -- K
  U4.q -- N1
  U5.j -- N1
  U5.k -- R
  U5.q -- OUT

@circuit #mux Mux
  place mux MX1 at 140 100 l=MX1
  place demux DX1 at 280 100 l=DX1
  MX1.a -- IN
  MX1.b -- A
  MX1.s -- SEL
  MX1.y -- MID
  DX1.a -- MID
  DX1.b -- B
  DX1.s -- SEL
  DX1.y -- OUT

@circuit #chip Chip
  place chip U1 at 200 100 74HC00
  U1.p1 -- IN
  U1.p2 -- A
  U1.p3 -- OUT
  U1.p4 -- B

@circuit #seg Seven segment
  place sevenseg DS1 at 140 100 8
  place sevenseg DS2 at 260 100 3
  DS1.in -- IN
  DS1.out -- MID
  DS2.in -- MID
  DS2.out -- OUT

@circuit #sub Subcircuit
  sub Bias
  IN -- R2 2k -- OUT
  OUT -- C1 100n -- GND
  end

@circuit #gndtee Tailless reference ground
  IN -- R4 1k -- OUT
  OUT -- TGND

@circuit #diode4 Full and laser diodes
  IN -- fulldiode D9 -- OUT
  OUT -- laser D10 -- GND

@circuit #source2 Single cell and dependent diamonds
  IN -- battery1 B2 1.5V -- OUT
  OUT -- esource E2 -- GND

@circuit #source3 Other dependent sources
  IN -- gsource G2 -- OUT
  OUT -- hsource H2 -- GND

@circuit #source4 Current dependent source
  IN -- fsource F2 -- OUT

@circuit #coilcute Cute inductor
  IN -- lcute L4 1m -- OUT

@circuit #tube2 Tetrode
  place tetrode V3 at 180 110 l=V3
  V3.a -- R4 2k -- VCC
  V3.k -- GND
  V3.g -- IN

@circuit #rf3 Receive and transmit antennas
  IN -- rxantenna RX1 -- GND
  OUT -- txantenna TX1 -- GND

@circuit #rf4 Transmission line
  IN -- tline TL1 -- OUT

@circuit #term2 Diamond terminal
  IN -- dpole T4 -- OUT

@circuit #jumper Jumper
  IN -- jumper JP1 -- OUT

@circuit #sw3 Opening and closing switches
  IN -- S6 opening -- OUT
  OUT -- S7 closing -- GND

@circuit #gateeu European gates
  style european
  place and G9 at 120 80 l=G9
  place or G10 at 260 80 l=G10
  G9.a -- IN
  G9.b -- A
  G9.y -- MID
  G10.a -- MID
  G10.b -- B
  G10.y -- OUT

@circuit #label Labels voltage and current
  style american
  Vin -- R1 10k v=Vin i=Iin -- Vout
  Vout -- pot P1 10k -- GND

@circuit #resist2 Variable resistor, memristor and varistor
  style american
  IN -- vres VR1 -- MID -- memristor MR1 -- OUT
  OUT -- mov MV1 -- GND

@circuit #therm2 PTC and NTC thermistors
  IN -- ptc TP1 -- OUT
  OUT -- ntc TN1 -- GND

@circuit #caps3 Piezo, CPE and ferroelectric
  IN -- piezo PZ1 -- OUT
  OUT -- cpe CP1 -- GND
  IN -- fec FC1 -- GND

@circuit #thyristors Thyristor and triac
  IN -- thyristor TH1 -- OUT
  OUT -- triac TR1 -- GND

@circuit #source5 Solar cell and nullor pair
  IN -- solar SL1 -- OUT
  OUT -- nullator NU1 -- GND
  IN -- norator NO1 -- GND

@circuit #mech2 Inerter
  IN -- inerter IN1 -- OUT

@circuit #reed Reed switch
  IN -- reed RD1 -- OUT

@circuit #smeter Square meter
  IN -- smeter SM1 -- GND

@circuit #misc2 Wiggly fuse, spark gap and neon
  IN -- wfuse WF1 -- OUT
  OUT -- sparkgap SG1 -- GND
  IN -- neon NE1 -- GND

@circuit #filters Filter blocks
  IN -- lowpass LP1 -- MID -- highpass HP1 -- OUT
  OUT -- bandpass BP1 -- A -- bandstop BS1 -- GND

@circuit #opens Short and open
  IN -- short SH1 -- OUT
  OUT -- open OP1 -- GND

@circuit #generics Generic bipoles
  IN -- generic G1 -- MID -- xgeneric X1 -- OUT
  OUT -- tgeneric T1 -- GND

@circuit #generics2 Filled and round generics
  IN -- sgeneric S1 -- OUT
  OUT -- ageneric A1 -- GND

@circuit #scope Oscilloscope and thermocouple
  IN -- oscope OS1 -- OUT
  OUT -- thermocouple TC1 -- GND

@circuit #visco Viscoelastic element
  IN -- viscoelastic VE1 -- OUT

@circuit #conn2 Jack and plug
  IN -- jack JK1 -- MID -- plug PL1 -- OUT

@circuit #igbt N-channel and P-channel IGBT
  place nigbt Q3 at 120 110 l=Q3
  place pigbt Q4 at 280 110 l=Q4
  Q3.b -- IN
  Q3.c -- VCC
  Q3.e -- GND
  Q4.b -- IN
  Q4.c -- GND
  Q4.e -- VEE

@circuit #photo Phototransistor
  place photo Q5 at 180 110 l=Q5
  Q5.b -- IN
  Q5.c -- VCC
  Q5.e -- GND

@circuit #ujt N-type and P-type UJT
  place nujt U6 at 120 110 l=U6
  place pujt U7 at 280 110 l=U7
  U6.e -- IN
  U6.b1 -- VCC
  U6.b2 -- GND
  U7.e -- A
  U7.b1 -- VCC
  U7.b2 -- GND

@circuit #hemt HEMT and bulk MOS
  place hemt H1 at 110 110 l=H1
  place nigfetebulk M3 at 270 110 l=M3
  H1.g -- IN
  H1.d -- VCC
  H1.s -- GND
  M3.g -- A
  M3.d -- VCC
  M3.s -- GND
  M3.bulk -- VEE

@circuit #tube3 Vacuum diode and nixie
  place vacdiode V4 at 120 110 l=V4
  place nixie NX1 at 280 120 l=NX1
  V4.a -- VCC
  V4.k -- GND
  NX1.a -- VCC
  NX1.k1 -- GND
  NX1.k4 -- TAP
  TAP -- OUT

@circuit #rf5 Circulator and coupler
  place circulator CR1 at 90 90 l=CR1
  place coupler CP2 at 230 90 l=CP2
  CR1.w -- IN
  CR1.e -- MID
  CR1.s -- GND
  CP2.w1 -- MID
  CP2.w2 -- A
  CP2.e1 -- OUT
  CP2.e2 -- B

@circuit #rf7 Microstrip line
  IN -- mstline MS1 -- OUT

@circuit #rf6 Magnetron and gyrator
  place magnetron MG1 at 110 100 l=MG1
  place gyrator GY1 at 270 100 l=GY1
  MG1.a -- VCC
  MG1.k -- GND
  GY1.p1 -- IN
  GY1.p2 -- GND
  GY1.s1 -- OUT
  GY1.s2 -- GND

@circuit #sw4 Rotary switch
  place rotary SW1 at 180 100 l=SW1
  SW1.in -- IN
  SW1.o1 -- A
  SW1.o2 -- OUT
  SW1.o3 -- GND

@circuit #gate4 Schmitt triggers
  place schmitt G11 at 120 80 l=G11
  place invschmitt G12 at 270 80 l=G12
  G11.in -- IN
  G11.out -- MID
  G12.in -- MID
  G12.out -- OUT

@circuit #diode5 Stroke diode
  IN -- strokediode D11 -- OUT

@circuit #mosd Depletion MOS
  place nmosd M4 at 120 110 l=M4
  place pmosd M5 at 280 110 l=M5
  M4.g -- IN
  M4.d -- VCC
  M4.s -- GND
  M5.g -- A
  M5.d -- VCC
  M5.s -- GND

@circuit #sw5 Cute switch
  IN -- cutesw CS1 -- OUT

@circuit #rf8 DIN antenna
  IN -- dinantenna E2 -- GND

@circuit #rf9 Waves
  IN -- waves WV1 -- OUT

@circuit #gate5 Transmission gate
  place tgate TG1 at 180 90 l=TG1
  TG1.in -- IN
  TG1.out -- OUT
  TG1.ctl -- CLK

@circuit #block4 Adder and allpass
  IN -- adder AD1 -- MID -- allpass AP1 -- OUT

@circuit #block5 AC to DC converter
  IN -- sacdc CV1 -- OUT

@circuit #conn3 BNC connector
  IN -- bnc BN1 -- OUT

@circuit #rf10 Wilkinson divider and resistive splitter
  place wilkinson WK1 at 120 100 l=WK1
  place splitter SP2 at 280 100 l=SP2
  WK1.in -- IN
  WK1.o1 -- A
  WK1.o2 -- OUT
  SP2.in -- A
  SP2.o1 -- B
  SP2.o2 -- GND

@circuit #rf11 Coupler and Mach-Zehnder
  place coupler2 CP3 at 110 90 l=CP3
  place mzm MZ1 at 270 90 l=MZ1
  CP3.w1 -- IN
  CP3.w2 -- MID
  CP3.e1 -- A
  CP3.e2 -- B
  MZ1.in -- A
  MZ1.out -- OUT
  MZ1.m -- CLK

@circuit #tran8 GaN HEMT and ISFET
  place ganhemt H2 at 120 110 l=H2
  place isfet Q8 at 280 110 l=Q8
  H2.g -- IN
  H2.d -- VCC
  H2.s -- GND
  Q8.g -- A
  Q8.d -- VCC
  Q8.s -- GND

@circuit #tran9 Logic-level IGBT and dynode
  place lnigbt Q9 at 120 110 l=Q9
  Q9.b -- IN
  Q9.c -- VCC
  Q9.e -- GND
  IN -- dynode DY1 -- GND

@circuit #rf12 Harmonics and stubs
  IN -- harmonics HM1 -- MID -- tlinestub TS1 -- OUT
  OUT -- mslstub MS2 -- GND

@circuit #amp2 Instrumentation and differential amplifiers
  place instamp U8 at 120 100 l=U8
  place fdopamp U9 at 280 100 l=U9
  U8.+ -- IN
  U8.- -- GND
  U8.out -- MID
  U9.+ -- MID
  U9.- -- GND
  U9.outp -- OUT
  U9.outm -- B

@circuit #block6 Four-port
  place fourport FP1 at 180 100 l=FP1
  FP1.w -- IN
  FP1.e -- OUT
  FP1.n -- VCC
  FP1.s -- GND

@circuit #noise Noise sources
  IN -- nv NV1 -- OUT
  OUT -- ni NI1 -- GND

@circuit #source6 Triangle and photovoltaic sources
  IN -- tv TV1 -- OUT
  OUT -- pvsource PV1 -- GND

@circuit #probe Current probe and tap
  IN -- qiprobe QP1 -- OUT
  OUT -- currtap CT1 -- GND

@circuit #misc3 Asymmetric fuse, squid and barrier
  IN -- afuse AF1 -- MID -- squid SQ1 -- OUT
  OUT -- barrier BR1 -- GND

@circuit #misc4 Bulb and surge arrester
  IN -- bulb BL1 -- OUT
  OUT -- surge SA1 -- GND

@circuit #conn4 IEC connector and proximity switch
  IN -- iecconn IC1 -- MID -- proximeter PX1 -- OUT

@circuit #rf13 Microstrip port and radial stub
  IN -- msport MP1 -- MID -- msrstub MS3 -- OUT

@circuit #block7 Voltage-controlled oscillator
  IN -- vco VC1 -- OUT

@circuit #chip2 DIP and QFP chips
  place dipchip U10 at 120 90 l=U10
  place qfpchip U11 at 280 90 l=U11
  U10.p1 -- IN
  U10.p3 -- MID
  U11.p1 -- MID
  U11.p3 -- OUT

@circuit #amp3 Transconductance amplifier
  place gmamp G13 at 180 90 l=G13
  G13.in -- IN
  G13.out -- OUT

@circuit #tran10 Photo PNP and logic-level P-IGBT
  place photopnp Q10 at 120 110 l=Q10
  place lpigbt Q11 at 280 110 l=Q11
  Q10.b -- IN
  Q10.c -- GND
  Q10.e -- VCC
  Q11.b -- A
  Q11.c -- GND
  Q11.e -- VCC

@circuit #source7 Photovoltaic module and double-zero sources
  IN -- pvmodule PM1 -- MID -- ioosource OO2 -- OUT
  OUT -- voosource OO1 -- GND

@circuit #probe2 Voltage probe, power probe and current loop
  IN -- qvprobe QV1 -- MID -- qpprobe QP2 -- OUT
  OUT -- iloop IL1 -- GND

@circuit #misc5 Open barrier, wiggly bulb and neon lamp
  IN -- openbarrier OB1 -- MID -- wbulb WB1 -- OUT
  OUT -- neonlampcc NL1 -- GND

@circuit #diode6 GTO and PUT
  IN -- gto GT1 -- MID -- put PU1 -- OUT

@circuit #jump2 Open and closed solder jumpers
  IN -- osjumper SJ1 -- MID -- csjumper SJ2 -- OUT

@circuit #rf14 Optical fiber and bare antenna
  IN -- fiber FB1 -- MID -- bareantenna BA1 -- OUT

@circuit #block8 DSP, FFT and detector
  IN -- dsp DS1 -- MID -- fft FF1 -- OUT
  OUT -- detector DT1 -- GND

@circuit #block9 Saturation, sigmoid and phase shifter
  IN -- saturation ST1 -- MID -- sigmoid SG2 -- OUT
  OUT -- phaseshifter PS1 -- GND

@circuit #block10 DC converter, camera and TV set
  IN -- sdcdc DC4 -- MID -- camera CM1 -- OUT
  OUT -- tvset TV3 -- GND

@circuit #misc6 AC and DC symbols and match
  IN -- acsymbol AC1 -- MID -- dcsymbol DC3 -- OUT
  OUT -- match MH1 -- GND

@circuit #gate6 IEEE and and or gates
  place ieeeand G14 at 120 90 l=G14
  place ieeeor G15 at 270 90 l=G15
  G14.a -- IN
  G14.b -- A
  G14.y -- MID
  G15.a -- MID
  G15.b -- B
  G15.y -- OUT

@circuit #tran11 Graphene FET, Schottky NPN and double-gate MOS
  place ngfet Q12 at 90 110 l=Q12
  place schottkynpn Q13 at 200 110 l=Q13
  place dgmos Q14 at 310 110 l=Q14
  Q12.g -- IN
  Q12.d -- VCC
  Q12.s -- GND
  Q13.b -- A
  Q13.c -- VCC
  Q13.e -- GND
  Q14.g -- B
  Q14.g2 -- MID
  Q14.d -- VCC
  Q14.s -- GND

@circuit #amp4 Plain and EN amplifiers
  place plainamp U12 at 120 100 l=U12
  place enamp U13 at 280 100 l=U13
  U12.+ -- IN
  U12.- -- GND
  U12.out -- MID
  U13.+ -- MID
  U13.- -- GND
  U13.out -- OUT

@circuit #source8 Transformer and three-winding sources
  IN -- oosourcetrans OT1 -- MID -- ooosource OT2 -- OUT
  OUT -- oosourceatrans OT3 -- GND

@circuit #sound3 Tailless microphone, IEC plug and socket
  IN -- tlmic TM1 -- MID -- iecplug IP1 -- OUT
  OUT -- iecsocket IS1 -- GND

@circuit #block11 DC to AC, AC to AC and three-phase converters
  IN -- sdcac CV2 -- MID -- sacac CV3 -- OUT
  OUT -- tacdc CV4 -- GND

@circuit #block12 Pi and T attenuators and bias-T
  IN -- piattenuator AT1 -- MID -- tattenuator AT2 -- OUT
  OUT -- biast BT1 -- GND

@circuit #block13 Generators and sine table
  IN -- bgenerator BG1 -- MID -- qgenerator QG1 -- OUT
  OUT -- sinetable SL1 -- GND

@circuit #block14 Register, comparison and variable phase shifter
  IN -- register RG1 -- MID -- allornothing AN1 -- OUT
  OUT -- vphaseshifter VP1 -- GND

@circuit #block15 Clock generator, variable pi attenuator and VGA
  IN -- cgenerator CG1 -- MID -- vpiattenuator AT3 -- OUT
  OUT -- vamp VG1 -- GND

@circuit #rf15 Generic splitter
  place genericsplitter GS1 at 200 100 l=GS1
  GS1.in -- IN
  GS1.o1 -- OUT
  GS1.o2 -- GND

@circuit #tran12 IGFET, depletion IGFET and T-gate MOS
  place nfet Q15 at 90 110 l=Q15
  place pfet Q16 at 200 110 l=Q16
  place tnmosd Q17 at 310 110 l=Q17
  Q15.g -- IN
  Q15.d -- VCC
  Q15.s -- GND
  Q16.g -- A
  Q16.d -- GND
  Q16.s -- VCC
  Q17.g -- B
  Q17.d -- VCC
  Q17.s -- GND

@circuit #tran13 Depletion P-IGFET and graphene P-FET
  place nfetd Q18 at 110 110 l=Q18
  place pfetd Q19 at 220 110 l=Q19
  place pgfet Q20 at 320 110 l=Q20
  Q18.g -- IN
  Q18.d -- VCC
  Q18.s -- GND
  Q19.g -- A
  Q19.d -- GND
  Q19.s -- VCC
  Q20.g -- B
  Q20.d -- VCC
  Q20.s -- GND

@circuit #gate7 Circle inverter and IEEE NAND
  place circleinv G16 at 110 90 l=G16
  place ieeenand G17 at 270 90 l=G17
  G16.in -- IN
  G16.out -- MID
  G17.a -- MID
  G17.b -- A
  G17.y -- OUT

@circuit #gate8 IEEE NOR and XOR
  place ieeenor G18 at 120 90 l=G18
  place ieeexor G19 at 280 90 l=G19
  G18.a -- IN
  G18.b -- A
  G18.y -- MID
  G19.a -- MID
  G19.b -- B
  G19.y -- OUT

@circuit #tube4 Multi-anode tube
  place matube V2 at 200 120 l=V2
  V2.a1 -- IN
  V2.a2 -- A
  V2.g -- B
  V2.k -- GND

@circuit #tube5 Photocathode
  IN -- photocatode PC1 -- OUT

@circuit #rf16 Bare receive and transmit antennas and clock wedge
  IN -- barerxantenna RX2 -- MID -- baretxantenna TX2 -- OUT
  OUT -- clockwedge CW1 -- GND

@circuit #misc7 Square source alias and cogged cute switch
  IN -- sqv VS3 -- MID -- cogsw CS2 -- OUT

@circuit #block16 Two-port blocks
  IN -- twoport TP1 -- MID -- twoportsplit TS1 -- OUT
  A -- ngenerator NG1 FM -- B

@circuit #filt2 Simplified and plot filters
  IN -- lowpass2 LP2 -- MID -- highpass2 HP2 -- OUT
  A -- lowpassp LP3 -- B

@circuit #filt3 More plot filters
  IN -- highpassp HP3 -- MID -- bandpassp BP3 -- OUT
  A -- notchp NP3 -- B

@circuit #filt4 Bandstop, resonant and variable allpass
  IN -- bandstopp BS3 -- MID -- resonantp RS3 -- OUT
  A -- vallpass VA1 -- B

@circuit #conv2 Three-phase converters and T attenuator
  IN -- tdcac CV5 -- MID -- tacac CV6 -- OUT
  A -- vtattenuator AT5 -- B

@circuit #rf17 Transceiver, SWR meter and power supply
  IN -- trx TR1 -- MID -- swr SW1 -- OUT
  A -- power PS1 -- B

@circuit #misc8 Grid node, DC source and diode tube
  IN -- gridnode GN1 -- MID -- dcvsource DV1 -- OUT
  A -- diodetube DT1 -- B

@circuit #misc9 Nullor, transmission arrow and delay line
  IN -- nullor NU1 -- MID -- trarrow TA1 -- OUT
  A -- tdax TD1 -- B

@circuit #sw6 Normally open and closed switches
  IN -- nos NS1 -- MID -- ncs NC1 -- OUT
  OUT -- spst SP1 -- GND

@circuit #sw7 Closed SPST, on-off-on and solder jumpers
  IN -- cspst SP2 -- MID -- oncs ON1 -- OUT
  A -- cdsjumper CJ1 -- B

@circuit #sw8 Open and sided double solder jumpers
  IN -- odsjumper OJ1 -- MID -- ldsjumper LJ1 -- OUT
  A -- rdsjumper RJ1 -- B

@circuit #sw9 Three-pin jumper
  place tjumper TJ1 at 200 100 l=TJ1
  TJ1.a -- IN
  TJ1.b -- OUT
  TJ1.c -- GND

@circuit #gate9 Circled inverter and wedge inverter
  IN -- notcirc NI1 -- MID -- wedgeinv WI1 -- OUT

@circuit #tran14 Schottky PNP and multi-collector BJT
  place schottkypnp Q21 at 110 110 l=Q21
  place bjtnpn Q22 at 270 110 l=Q22
  Q21.b -- IN
  Q21.e -- VCC
  Q21.c -- GND
  Q22.b -- A
  Q22.c -- VCC
  Q22.e -- GND

@circuit #tran15 Multi-emitter PNP and body diode
  place bjtpnp Q23 at 110 110 l=Q23
  place bodydiode Q24 at 270 110 l=Q24
  Q23.b -- IN
  Q23.e -- VCC
  Q23.c -- GND
  Q24.b -- A
  Q24.c -- VCC
  Q24.e -- GND

@circuit #fet8 Enhancement and depletion IGFETs
  place nigfete M21 at 110 110 l=M21
  place nigfetd M22 at 270 110 l=M22
  M21.g -- IN
  M21.d -- VCC
  M21.s -- GND
  M22.g -- A
  M22.d -- VCC
  M22.s -- GND

@circuit #fet9 P-channel depletion and FDSOI back gate
  place pigfetd M23 at 110 110 l=M23
  place fdsoi M24 at 270 110 l=M24
  M23.g -- IN
  M23.d -- VCC
  M23.s -- GND
  M24.g -- A
  M24.d -- VCC
  M24.s -- GND

@circuit #tube6 Pentode with suppressor tied to cathode
  place pentodesc V3 at 200 120 l=V3
  V3.g -- IN
  V3.a -- VCC
  V3.k -- GND

@circuit #mux2 Multiplexer-demultiplexer
  place muxdemux MD1 at 200 100 l=MD1
  MD1.a -- IN
  MD1.b -- A
  MD1.s -- SEL
  MD1.y -- OUT

@circuit #seg2 Bare seven-segment outline
  place bare7seg DS3 at 200 110 l=DS3
  DS3.in -- IN
  DS3.out -- OUT

@circuit #misc10 Electromechanical block
  IN -- elmech EM1 -- OUT

@circuit #sense1 Sine generic and sensors
  IN -- singeneric SG1 -- MID -- sresistor SR1 -- OUT
  A -- scapacitor SC1 -- B

@circuit #coil2 Inductive sensor and choke
  IN -- sinductor SL1 -- OUT
  A -- choke CH1 -- B

@circuit #diode7 ZZ, Shockley and bidirectional diodes
  IN -- zzener DZ1 -- MID -- shockley DS1 -- OUT
  A -- bidiode DB1 -- B

@circuit #thy2 Bar GTO and IGCT
  IN -- gtobar GB1 -- MID -- agtobar GA1 -- OUT
  A -- igct IG1 -- B

@circuit #source9 Baertty and American sources
  IN -- baertty BT1 -- MID -- vsourceam VA1 -- OUT
  A -- isourceam IA1 -- B

@circuit #source10 DC current source and round meter
  IN -- dcisource DI1 -- MID -- rmeterwa RM1 -- OUT
  A -- iloop2 IL2 -- B

@circuit #misc11 Neon anode lamp, reversed buzzer and multiwire
  IN -- neonlampac NL2 -- MID -- rbuzzer RB1 -- OUT
  A -- multiwire MW1 -- B

@circuit #block17 Boxed VCO, ideal lowpass and bare line
  IN -- vcobox VB1 -- MID -- lowpassi LI1 -- OUT
  A -- baretline BL1 -- B

@circuit #sw10 Push buttons and closing normally closed
  IN -- ncpb PB1 -- MID -- nopbc PB2 -- OUT
  A -- cncs CN1 -- B

@circuit #term3 Square and open diamond terminals
  IN -- squarepole SQ1 -- MID -- odiamondpole OD1 -- OUT
  A -- osquarepole OS1 -- B

@circuit #conn5 Left plug and right socket
  IN -- iecplugl PL1 -- OUT
  A -- iecsocketr SK1 -- B

@circuit #source11 Wikipedia nullator and norator
  IN -- nullatorw NW1 -- OUT
  A -- noratorw NR1 -- B

@circuit #fet10 P-channel enhancement IGFET
  place pigfete M25 at 200 110 l=M25
  M25.g -- IN
  M25.d -- VCC
  M25.s -- GND

@circuit #tran16 Circled NPN
  place circnpn Q25 at 200 110 l=Q25
  Q25.b -- IN
  Q25.c -- VCC
  Q25.e -- GND

@circuit #tube7 Diode tube with filament
  place filamenttube V4 at 200 120 l=V4
  V4.a -- IN
  V4.k -- GND
  V4.f1 -- A
  V4.f2 -- B

@circuit #amp5 Differential instrumentation and mono amplifier
  place fdinstamp U30 at 120 110 l=U30
  place plainmono U31 at 280 110 l=U31
  U30.+ -- IN
  U30.- -- GND
  U30.outp -- OUT
  U31.in -- A
  U31.out -- B

@circuit #amp6 Instrumentation amplifier with gain terminals
  place instampra U32 at 200 110 l=U32
  U32.+ -- IN
  U32.- -- GND
  U32.out -- OUT
  U32.ra1 -- A
  U32.ra2 -- B

@circuit #gate10 IEEE not, buffer and xnor
  place ieeenot G30 at 90 100 l=G30
  place ieeebuffer G31 at 200 100 l=G31
  place ieeexnor G32 at 310 100 l=G32
  G30.in -- IN
  G30.out -- A
  G31.in -- MID
  G31.out -- B
  G32.a -- IN
  G32.b -- GND
  G32.y -- OUT

@circuit #gate11 IEEE Schmitt and transmission gate
  place ieeeschmitt G33 at 120 100 l=G33
  place ieeetgate G34 at 280 100 l=G34
  G33.in -- IN
  G33.out -- OUT
  G34.in -- A
  G34.out -- B
  G34.ctl -- SEL

@circuit #mux3 Arithmetic logic unit
  place alu AL1 at 200 110 l=AL1
  AL1.a -- IN
  AL1.b -- A
  AL1.s -- SEL
  AL1.y -- OUT

@circuit #surge2 European and American surge arresters
  IN -- eusurge EU1 -- OUT
  A -- amsurge AM1 -- B

@circuit #mw2 Double and triple multiwire
  IN -- bmultiwire BM1 -- OUT
  A -- tmultiwire TM2 -- B

@circuit #conn6 Left socket and right plug
  IN -- iecsocketl SL2 -- OUT
  A -- iecplugr PR1 -- B

@circuit #sw11 Opening normally open and open push button
  IN -- onos ON2 -- MID -- cnos CN2 -- OUT
  A -- ncpbo PB3 -- B

@circuit #sw12 Cute closed switch
  IN -- ccsw CS3 -- OUT

@circuit #sw13 Cute SPDT positions
  place cutespdtup SU1 at 70 110 l=SU1
  place cutespdtmid SM1 at 200 110 l=SM1
  place cutespdtdown SD1 at 330 110 l=SD1
  SU1.in -- IN
  SU1.o1 -- A
  SM1.in -- MID
  SM1.o2 -- B
  SD1.in -- P
  SD1.o2 -- GND

@circuit #sw14 Node SPDT
  place spdtnode SN1 at 200 110 l=SN1
  SN1.in -- IN
  SN1.o1 -- OUT
  SN1.o2 -- GND

@circuit #gate12 IEEE inverting Schmitt and double transmission gate
  place ieeeinvschmitt G35 at 120 100 l=G35
  place ieeedtgate G36 at 280 100 l=G36
  G35.in -- IN
  G35.out -- OUT
  G36.in -- A
  G36.out -- B
  G36.ctl -- SEL
  G36.ctl2 -- MID

@circuit #amp7 Mono transconductance amplifier
  place gmmono U33 at 200 110 l=U33
  U33.in -- IN
  U33.out -- OUT

@circuit #tube8 Vacuum fluorescent display
  place vfd V5 at 160 140 l=V5
  V5.a1 -- IN
  V5.a2 -- A
  V5.a3 -- A3
  V5.f1 -- GND
  V5.f2 -- B

@circuit #meter3 Round meter
  IN -- rmeter RM2 -- OUT

@circuit #source12 Controlled sine sources and empty controlled source
  IN -- cvsourcesin CS2 -- MID -- cisourcesin CI2 -- OUT
  A -- ecsource EC1 -- B

@circuit #filt5 Ideal highpass and bandpass
  IN -- highpassi HI1 -- OUT
  A -- bandpassi BI1 -- B

@circuit #arr2 Input arrow
  IN -- inputarrow IA2 -- OUT

@circuit #seg3 Seven segment with decimal dot
  place dotseg DS4 at 200 110 l=DS4
  DS4.in -- IN
  DS4.out -- OUT

@circuit #gate13 European blank ports
  place blankport G37 at 120 100 l=G37
  place blanknot G38 at 280 100 l=G38
  G37.a -- IN
  G37.b -- A
  G37.y -- MID
  G38.a -- MID
  G38.y -- OUT

@circuit #add1 One-bit adder
  place onebit OA1 at 200 110 l=OA1
  OA1.a -- IN
  OA1.b -- A
  OA1.cin -- GND
  OA1.y -- OUT
  OA1.cout -- B

@circuit #sw15 Cute open, closing and opening switches
  IN -- cosw CO1 -- MID -- ccgsw CG1 -- OUT
  A -- cogsw OG1 -- B

@circuit #source13 Cute european and American controlled sources
  IN -- vsourcec VC2 -- MID -- isourcec IC2 -- OUT
  P -- cvsourceam VA2 -- Q
  A -- cisourceam IA2 -- B

@circuit #misc12 Gas-filled spark gap
  IN -- sparksgas SG2 -- OUT

@circuit #source14 Cute controlled sources
  IN -- cvsourcec VC3 -- MID -- cisourcec IC3 -- OUT

@circuit #misc13 Enclosed spark and American inductors
  IN -- sparkcircle SC1 -- MID -- lamerican LA1 -- OUT
  P -- lvaram LV1 -- Q

@circuit #core2 Transformer core and double bipole
  place tcore TC1 at 120 90 l=TC1
  place dblbipole DB1 at 250 170 l=DB1
  TC1.p1 -- IN
  TC1.p2 -- GND
  TC1.s1 -- OUT
  TC1.s2 -- GND
  DB1.p1 -- P
  DB1.p2 -- Q
  DB1.s1 -- A
  DB1.s2 -- B

@circuit #amp8 Boxed and path instrumentation amplifiers
  P -- iamp IA3 -- Q
  place boxinstamp IA2 at 160 150 l=IA2
  IA2.+ -- IN
  IA2.- -- REF
  IA2.out -- OUT

@circuit #ff3 JK with asynchronous set and reset
  place jksr U6 at 160 110 l=JKSR
  U6.j -- J
  U6.k -- K
  U6.set -- SET
  U6.rst -- RST
  U6.q -- OUT

@circuit #sw16 Cute SPDT arrows
  place cutearrowup SU2 at 120 70 l=SU2
  place cutearrowmid SU3 at 120 120 l=SU3
  place cutearrowdown SU4 at 120 170 l=SU4
  SU2.in -- IN
  SU2.o1 -- A
  SU3.in -- MID
  SU3.o1 -- B
  SU4.in -- N
  SU4.o2 -- C

@circuit #seg4 Hex seven segment
  place sevenseg DS8 at 110 100 A l=HA
  place sevenseg DS9 at 270 100 F l=HF
  DS8.in -- IN
  DS8.out -- MID
  DS9.in -- MID
  DS9.out -- OUT

@circuit #caps4 Curved capacitor
  IN -- ccurve C5 10u -- OUT

@circuit #diode8 Full zener, Schottky and LED
  IN -- fullzener D11 5V -- MID -- fullschottky D12 -- OUT
  P -- fullled D13 -- Q

@circuit #thy3 Full thyristor and triac
  IN -- fullthyristor TY2 -- OUT
  P -- fulltriac TR2 -- Q

@circuit #misc14 Gas-filled surge arresters
  IN -- eugas EG1 -- OUT
  A -- amgas AG1 -- B

@circuit #gate14 Path not, buffer and Schmitt
  IN -- pathnot N1 -- MID -- pathbuffer B1 -- OUT
  P -- pathschmitt SM2 -- Q

@circuit #caps5 Capacitive sensor
  IN -- capsense CS2 -- OUT

@circuit #gate15 Path inverting Schmitt and transmission gates
  IN -- pathinvschmitt IS2 -- OUT
  A -- pathtgate TG2 -- MID -- pathdtgate TG3 -- B

@circuit #coil4 Variable cute and European inductors
  IN -- lvarcute LV2 -- OUT
  A -- lvareu LV3 -- B

@circuit #diode9 Full ZZ, tunnel and photodiode
  IN -- fullzzener DZ2 -- MID -- fulltunnel DT2 -- OUT
  A -- fullphoto DP2 -- B

@circuit #diode10 Full varicap, TVS, Shockley and bidirectional
  IN -- fullvarcap CV2 -- MID -- fulltvs DV2 -- OUT
  P -- fullshockley DS2 -- Q
  A -- fullbidiode DB2 -- B

@circuit #thy4 Full GTO, PUT and IGCT
  IN -- fullgto GT2 -- MID -- fullput PU2 -- OUT
  A -- fulligct IG2 -- B

@circuit #thy5 Full bar GTO
  IN -- fullgtobar GB2 -- MID -- fullagtobar GA2 -- OUT

@circuit #diode11 Stroke Schottky, Zener and ZZ diodes
  IN -- strokeschottky D14 -- MID -- strokezener D15 -- OUT
  A -- strokezzener D16 -- B

@circuit #diode12 Stroke tunnel, photo, LED and laser
  IN -- stroketunnel D17 -- MID -- strokephoto D18 -- OUT
  P -- strokeled D19 -- Q
  A -- strokelaser D20 -- B

@circuit #diode13 Stroke varicap and TVS, full laser
  IN -- strokevarcap CV3 -- MID -- stroketvs DV3 -- OUT
  A -- fulllaser DL2 -- B

@circuit #thy6 Stroke thyristor, PUT and GTO
  IN -- strokethyristor TY3 -- MID -- strokeput PU3 -- OUT
  A -- strokegto GT3 -- B

@circuit #thy7 Stroke bar GTO and IGCT
  IN -- strokegtobar GB3 -- MID -- strokeagtobar GA3 -- OUT
  A -- strokeigct IG3 -- B
