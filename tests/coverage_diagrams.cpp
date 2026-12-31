#include <stdexcept>
#include <string>
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
using namespace typiset;

static bool rejects(auto f) {
    try {
        f();
    } catch (...) {
        return true;
    }
    return false;
}

static Document circuit(const std::string& rows) {
    return compile("@import circuit\n@circuit\n  " + rows);
}

static Document sequence(const std::string& rows) {
    return compile("@import sequence\n@sequence\n  " + rows);
}

static Document timing(const std::string& rows) {
    return compile("@import sequence\n@timing\n  " + rows);
}

TEST_CASE("legacy circuit, sequence and timing manuscripts still compile") {
    auto rc = circuit("Vin -- R1 10k -- Vout\n  Vout -- C1 100nF -- GND");
    CHECK(rc.blocks.at(1).text.find("R1 10k") != std::string::npos);
    CHECK(rc.blocks.at(1).text.find("C1 100nF") != std::string::npos);
    auto pol = circuit("IN -- D1 Si -- OUT\n  IN -- V1 5V -- GND\n  "
                       "OUT -- R1 1k -- GND\n  OUT -- C1 1nF -- GND");
    CHECK(pol.blocks.at(1).text.find("D1 Si") != std::string::npos);
    auto acq = circuit("Vin -- I1 2A -- Vout\n  Vout -- S1 closed -- GND");
    CHECK(acq.blocks.at(1).text.find("I1 2A") != std::string::npos);
    auto seq = sequence("Client => Resolver: fetch\n  Resolver => Resolver: parse\n  "
                        "return: key\n  Resolver => Cache: lookup\n  return: value\n  "
                        "return: response");
    CHECK(seq.blocks.at(1).text.find("box 195 61 205 267") != std::string::npos);
    auto opt = sequence("Client => Resolver: fetch\n  opt hit\n  Resolver -> Cache: get\n  "
                        "Cache --> Resolver: value\n  end\n  return: value");
    CHECK(opt.blocks.at(1).text.find("opt hit") != std::string::npos);
    auto bus = timing("Clock:  0101 0101 0101\n  Grant A: 1111 0000 0000\n  "
                      "Grant B: 0000 0011 1111\n  Data:    X101 ZZX0 1010");
    CHECK(bus.blocks.at(1).text.find("line 154 45 154 28") != std::string::npos);
    auto wave = timing("CLK: CCCC\n  DATA: =A0= =A1= =ZZ= =FF=");
    CHECK(wave.blocks.at(1).text.find("A0") != std::string::npos);
    CHECK(timing("Bus: 0x z1").blocks.at(1).text == timing("Bus: 0XZ1").blocks.at(1).text);
}

TEST_CASE("circuit labels, styles, supplies and catalogue families") {
    auto labelled = circuit("style american\n  Vin -- R1 10k v=Vin i=Iin -- Vout\n  "
                            "Vout -- pot P1 10k -- GND\n  Vin -- battery B1 9V -- GND");
    const auto& ink = labelled.blocks.at(1).text;
    CHECK(ink.find("Vin") != std::string::npos);
    CHECK(ink.find("Iin") != std::string::npos);
    CHECK(ink.find("P1 10k") != std::string::npos);
    auto placed = circuit("place npn Q1 at 90 80 l=Q1\n  place and G1 at 190 80 l=G1\n  "
                          "place opamp U1 at 290 80 l=U1\n  place sevenseg DS1 at 360 80 8");
    CHECK(placed.blocks.at(1).text.find("Q1") != std::string::npos);
    CHECK(placed.blocks.at(1).text.find("G1") != std::string::npos);
    CHECK(placed.blocks.at(1).text.find("U1") != std::string::npos);
    auto more = circuit("place nmos M1 at 80 70 l=M1\n  place dff U2 at 180 70 l=FF\n  "
                        "place mux MX at 280 70 l=MX\n  place chip U3 at 350 70 74HC00\n  "
                        "place transformer T1 at 80 150 l=T1\n  place triode V1 at 200 150 l=V1");
    CHECK(more.blocks.at(1).text.find("M1") != std::string::npos);
    CHECK(more.blocks.at(1).text.find("T1") != std::string::npos);
    auto family = circuit("IN -- zener D1 5V -- OUT\n  OUT -- ammeter A1 -- GND\n  "
                          "IN -- spring K1 -- MID\n  MID -- fuse F1 -- VCC\n  "
                          "IN -- motor M1 -- VEE");
    CHECK(family.blocks.at(1).text.find("D1 5V") != std::string::npos);
    auto sub = circuit("sub Bias\n  IN -- R1 10k -- OUT\n  end");
    CHECK(sub.blocks.at(1).text.find("Bias") != std::string::npos);
    auto bus = circuit("bus DATA 8 from A to B\n  A -- R1 1k -- B");
    CHECK(bus.blocks.at(1).text.find("DATA/8") != std::string::npos);
    CHECK(circuit("A -- S1 push -- B").blocks.at(1).text.find("S1 push") != std::string::npos);
    CHECK(circuit("cross 200 80\n  IN -- R1 1k -- OUT").blocks.size() == 2);
    CHECK(circuit("IN -- lamp L1 -- GND\n  IN -- antenna E1 -- VCC").blocks.size() == 2);
    CHECK(circuit("IN -- ccute C4 47n -- OUT").blocks.at(1).text.find("C4 47n") !=
          std::string::npos);
    CHECK(circuit("IN -- R3 1k -- OUT\n  OUT -- NGND").blocks.at(1).text.find("R3 1k") !=
          std::string::npos);
    CHECK(circuit("IN -- fulldiode D9 -- OUT\n  OUT -- TGND").blocks.at(1).text.find("D9") !=
          std::string::npos);
    CHECK(circuit("IN -- battery1 B2 1.5V -- OUT").blocks.at(1).text.find("B2 1.5V") !=
          std::string::npos);
    CHECK(circuit("IN -- lcute L4 1m -- OUT").blocks.at(1).text.find("L4 1m") != std::string::npos);
    CHECK(circuit("IN -- S6 opening -- OUT").blocks.at(1).text.find("S6 opening") !=
          std::string::npos);
    CHECK(circuit("IN -- vres VR1 -- OUT\n  OUT -- TLGND").blocks.at(1).text.find("VR1") !=
          std::string::npos);
    CHECK(circuit("IN -- thyristor TH1 -- OUT\n  OUT -- EGND").blocks.at(1).text.find("TH1") !=
          std::string::npos);
    CHECK(
        circuit("IN -- short SH1 -- OUT\n  OUT -- open OP1 -- GND").blocks.at(1).text.find("SH1") !=
        std::string::npos);
    CHECK(circuit("IN -- generic G1 -- OUT\n  OUT -- oscope OS1 -- GND")
              .blocks.at(1)
              .text.find("OS1") != std::string::npos);
    CHECK(circuit("place nigbt Q3 at 120 110 l=Q3\n  Q3.b -- IN\n  Q3.c -- VCC\n  Q3.e -- GND")
              .blocks.at(1)
              .text.find("Q3") != std::string::npos);
    CHECK(circuit("place photo Q5 at 120 110 l=Q5\n  Q5.c -- VCC\n  Q5.e -- GND")
              .blocks.at(1)
              .text.find("Q5") != std::string::npos);
    CHECK(circuit("place schmitt G11 at 120 80 l=G11\n  G11.in -- IN\n  G11.out -- OUT")
              .blocks.at(1)
              .text.find("G11") != std::string::npos);
    CHECK(circuit("IN -- mstline MS1 -- OUT\n  IN -- lowpass LP1 -- GND")
              .blocks.at(1)
              .text.find("MS1") != std::string::npos);
    CHECK(circuit("IN -- adc U1 -- MID -- dac U2 -- OUT\n  OUT -- filter F1 -- GND")
              .blocks.at(1)
              .text.find("U1") != std::string::npos);
    CHECK(circuit("IN -- mixer MX1 -- OUT\n  OUT -- oscillator OSC1 -- GND")
              .blocks.at(1)
              .text.find("MX1") != std::string::npos);
    CHECK(circuit("IN -- strokediode D11 -- OUT\n  IN -- cutesw CS1 -- GND")
              .blocks.at(1)
              .text.find("D11") != std::string::npos);
    CHECK(circuit("place nmosd M4 at 120 110 l=M4\n  M4.g -- IN\n  M4.d -- VCC\n  M4.s -- GND")
              .blocks.at(1)
              .text.find("M4") != std::string::npos);
}

TEST_CASE("logic gates and signal processing") {
    CHECK(circuit("place tgate TG1 at 180 90 l=TG1\n  TG1.in -- IN\n  TG1.out -- OUT")
              .blocks.at(1)
              .text.find("TG1") != std::string::npos);
    CHECK(circuit("IN -- adder AD1 -- MID -- allpass AP1 -- OUT\n  OUT -- sacdc CV1 -- GND")
              .blocks.at(1)
              .text.find("AD1") != std::string::npos);
    CHECK(
        circuit("IN -- bnc BN1 -- OUT\n  IN -- dynode DY1 -- GND").blocks.at(1).text.find("BN1") !=
        std::string::npos);
    CHECK(circuit("IN -- harmonics HM1 -- MID -- tlinestub TS1 -- OUT\n  OUT -- mslstub MS2 -- GND")
              .blocks.at(1)
              .text.find("TS1") != std::string::npos);
    CHECK(circuit("place wilkinson WK1 at 120 100 l=WK1\n  WK1.in -- IN\n  WK1.o1 -- OUT")
              .blocks.at(1)
              .text.find("WK1") != std::string::npos);
    CHECK(circuit("place ganhemt H2 at 120 110 l=H2\n  H2.g -- IN\n  H2.d -- VCC\n  H2.s -- GND")
              .blocks.at(1)
              .text.find("H2") != std::string::npos);
    CHECK(circuit("place fdopamp U9 at 180 100 l=U9\n  U9.+ -- IN\n  U9.outp -- OUT")
              .blocks.at(1)
              .text.find("U9") != std::string::npos);
    CHECK(circuit("IN -- nv NV1 -- MID -- tv TV1 -- OUT\n  OUT -- ni NI1 -- GND")
              .blocks.at(1)
              .text.find("NV1") != std::string::npos);
    CHECK(circuit("IN -- vco VC1 -- OUT\n  IN -- bulb BL1 -- GND").blocks.at(1).text.find("VC1") !=
          std::string::npos);
    CHECK(circuit("place dipchip U10 at 120 90 l=U10\n  U10.p1 -- IN\n  U10.p3 -- OUT")
              .blocks.at(1)
              .text.find("U10") != std::string::npos);
    CHECK(circuit(
              "place photopnp Q10 at 120 110 l=Q10\n  Q10.b -- IN\n  Q10.e -- VCC\n  Q10.c -- GND")
              .blocks.at(1)
              .text.find("Q10") != std::string::npos);
    CHECK(circuit("IN -- pvmodule PM1 -- MID -- gto GT1 -- OUT\n  OUT -- fiber FB1 -- GND")
              .blocks.at(1)
              .text.find("PM1") != std::string::npos);
    CHECK(circuit("IN -- dsp DS1 -- MID -- fft FF1 -- OUT\n  IN -- camera CM1 -- GND")
              .blocks.at(1)
              .text.find("DS1") != std::string::npos);
    CHECK(circuit("place ieeeand G14 at 120 90 l=G14\n  G14.a -- IN\n  G14.y -- OUT")
              .blocks.at(1)
              .text.find("G14") != std::string::npos);
    CHECK(circuit("place ngfet Q12 at 120 110 l=Q12\n  Q12.g -- IN\n  Q12.d -- VCC\n  Q12.s -- GND")
              .blocks.at(1)
              .text.find("Q12") != std::string::npos);
    CHECK(
        circuit("IN -- oosourcetrans OT1 -- MID -- sdcac CV2 -- OUT\n  OUT -- register RG1 -- GND")
            .blocks.at(1)
            .text.find("OT1") != std::string::npos);
    CHECK(circuit("IN -- piattenuator AT1 -- MID -- tlmic TM1 -- OUT\n  IN -- sqv VS3 -- GND")
              .blocks.at(1)
              .text.find("AT1") != std::string::npos);
    CHECK(circuit("place nfet Q15 at 120 110 l=Q15\n  Q15.g -- IN\n  Q15.d -- VCC\n  Q15.s -- GND")
              .blocks.at(1)
              .text.find("Q15") != std::string::npos);
    CHECK(circuit("place ieeenand G17 at 160 90 l=G17\n  G17.a -- IN\n  G17.y -- OUT")
              .blocks.at(1)
              .text.find("G17") != std::string::npos);
}

TEST_CASE("tubes and network components") {
    CHECK(circuit("place matube V2 at 140 110 l=V2\n  V2.a1 -- IN\n  V2.k -- GND")
              .blocks.at(1)
              .text.find("V2") != std::string::npos);
    CHECK(circuit("IN -- twoport TP1 -- OUT\n  OUT -- lowpassp LP3 -- GND")
              .blocks.at(1)
              .text.find("TP1") != std::string::npos);
    CHECK(
        circuit("place nigfete M21 at 120 110 l=M21\n  M21.g -- IN\n  M21.d -- VCC\n  M21.s -- GND")
            .blocks.at(1)
            .text.find("M21") != std::string::npos);
    CHECK(
        circuit("place bjtnpn Q22 at 120 110 l=Q22\n  Q22.b -- IN\n  Q22.c -- VCC\n  Q22.e -- GND")
            .blocks.at(1)
            .text.find("Q22") != std::string::npos);
    CHECK(circuit("IN -- singeneric SG1 -- OUT\n  OUT -- zzener DZ1 -- GND")
              .blocks.at(1)
              .text.find("SG1") != std::string::npos);
    CHECK(circuit("IN -- gtobar GB1 -- MID -- choke CH1 -- OUT\n  OUT -- multiwire MW1 -- GND")
              .blocks.at(1)
              .text.find("GB1") != std::string::npos);
    CHECK(
        circuit("place pigfete M25 at 120 110 l=M25\n  M25.g -- IN\n  M25.d -- VCC\n  M25.s -- GND")
            .blocks.at(1)
            .text.find("M25") != std::string::npos);
    CHECK(circuit("place alu AL1 at 160 100 l=AL1\n  AL1.a -- IN\n  AL1.y -- OUT")
              .blocks.at(1)
              .text.find("AL1") != std::string::npos);
    CHECK(circuit("place ieeenot G30 at 140 90 l=G30\n  G30.in -- IN\n  G30.out -- OUT")
              .blocks.at(1)
              .text.find("G30") != std::string::npos);
    CHECK(circuit("IN -- bmultiwire BM1 -- OUT\n  OUT -- ccsw CS3 -- GND")
              .blocks.at(1)
              .text.find("BM1") != std::string::npos);
    CHECK(circuit("IN -- cvsourcesin CS2 -- OUT\n  OUT -- highpassi HI1 -- GND")
              .blocks.at(1)
              .text.find("CS2") != std::string::npos);
    CHECK(circuit("place cutespdtup SU1 at 120 110 l=SU1\n  SU1.in -- IN\n  SU1.o1 -- OUT")
              .blocks.at(1)
              .text.find("SU1") != std::string::npos);
    CHECK(circuit("place vfd V5 at 140 110 l=V5\n  V5.a1 -- IN\n  V5.f1 -- GND")
              .blocks.at(1)
              .text.find("V5") != std::string::npos);
    CHECK(circuit("place onebit OA1 at 140 100 l=OA1\n  OA1.a -- IN\n  OA1.y -- OUT")
              .blocks.at(1)
              .text.find("OA1") != std::string::npos);
    CHECK(circuit("IN -- cosw CO1 -- OUT\n  OUT -- sparksgas SG2 -- GND")
              .blocks.at(1)
              .text.find("CO1") != std::string::npos);
    CHECK(circuit("IN -- vsourcec VC2 -- OUT\n  OUT -- cvsourceam VA2 -- GND")
              .blocks.at(1)
              .text.find("VC2") != std::string::npos);
}

TEST_CASE("sources and switch variants") {
    CHECK(circuit("IN -- cvsourcec VC3 -- OUT\n  OUT -- sparkcircle SC1 -- GND")
              .blocks.at(1)
              .text.find("VC3") != std::string::npos);
    CHECK(circuit("IN -- lamerican LA1 -- OUT\n  OUT -- lvaram LV1 -- GND")
              .blocks.at(1)
              .text.find("LA1") != std::string::npos);
    CHECK(circuit("place tcore TC1 at 120 100 l=TC1\n  TC1.p1 -- IN\n  TC1.s1 -- OUT")
              .blocks.at(1)
              .text.find("TC1") != std::string::npos);
    CHECK(circuit("place dblbipole DB1 at 160 100 l=DB1\n  DB1.p1 -- IN\n  DB1.s1 -- OUT")
              .blocks.at(1)
              .text.find("DB1") != std::string::npos);
    CHECK(circuit("place boxinstamp IA2 at 140 100 l=IA2\n  IA2.+ -- IN\n  IA2.out -- OUT")
              .blocks.at(1)
              .text.find("IA2") != std::string::npos);
    CHECK(circuit("IN -- iamp IA3 -- OUT").blocks.at(1).text.find("IA3") != std::string::npos);
    CHECK(circuit("place jksr U6 at 160 110 l=JKSR\n  U6.j -- J\n  U6.q -- OUT")
              .blocks.at(1)
              .text.find("JKSR") != std::string::npos);
    CHECK(circuit("place cutearrowup SU2 at 120 110 l=SU2\n  SU2.in -- IN\n  SU2.o1 -- OUT")
              .blocks.at(1)
              .text.find("SU2") != std::string::npos);
    CHECK(circuit("place sevenseg DS8 at 120 100 A l=HA\n  DS8.in -- IN\n  DS8.out -- OUT")
              .blocks.at(1)
              .text.find("HA") != std::string::npos);
    CHECK(circuit("IN -- ccurve C5 10u -- OUT\n  OUT -- fullzener D11 -- GND")
              .blocks.at(1)
              .text.find("C5") != std::string::npos);
    CHECK(circuit("IN -- fullthyristor TY2 -- OUT\n  OUT -- eugas EG1 -- GND")
              .blocks.at(1)
              .text.find("TY2") != std::string::npos);
    CHECK(circuit("IN -- pathnot N1 -- OUT\n  OUT -- pathschmitt SM2 -- GND")
              .blocks.at(1)
              .text.find("N1") != std::string::npos);
    CHECK(circuit("IN -- capsense CS2 -- OUT\n  OUT -- pathtgate TG2 -- GND")
              .blocks.at(1)
              .text.find("CS2") != std::string::npos);
    CHECK(circuit("IN -- lvarcute LV2 -- OUT\n  OUT -- lvareu LV3 -- GND")
              .blocks.at(1)
              .text.find("LV2") != std::string::npos);
    CHECK(circuit("IN -- fullzzener DZ2 -- OUT\n  OUT -- fullphoto DP2 -- GND")
              .blocks.at(1)
              .text.find("DZ2") != std::string::npos);
    CHECK(circuit("IN -- fullgto GT2 -- OUT\n  OUT -- fulligct IG2 -- GND")
              .blocks.at(1)
              .text.find("GT2") != std::string::npos);
    CHECK(circuit("IN -- strokeschottky D14 -- OUT\n  OUT -- fulllaser DL2 -- GND")
              .blocks.at(1)
              .text.find("D14") != std::string::npos);
    CHECK(circuit("IN -- strokethyristor TY3 -- OUT\n  OUT -- strokeigct IG3 -- GND")
              .blocks.at(1)
              .text.find("TY3") != std::string::npos);
}

TEST_CASE("sequence bias and notes") {
    CHECK(sequence("instance Cache\n  bias Cache 8\n  Client -> Cache: ping")
              .blocks.at(1)
              .text.find("Cache +8") != std::string::npos);
    CHECK(sequence("Client -> Cache: ping\n  note Cache: hit\n  Cache --> Client: pong")
              .blocks.at(1)
              .text.find("hit") != std::string::npos);
}

TEST_CASE("circuit rejects unknown parts, bad switches and stray subcircuit ends") {
    CHECK(rejects([] { circuit("A -- X1 5 -- B"); }));
    CHECK(rejects([] { circuit("A -- reverse R1 10 -- B"); }));
    CHECK(rejects([] { circuit("A -- S1 shut -- B"); }));
    CHECK(rejects([] { circuit("place nope Q1 at 10 10"); }));
    CHECK(rejects([] { circuit("end"); }));
    CHECK(rejects([] { circuit("sub Bias\n  IN -- R1 10k -- OUT"); }));
    CHECK(rejects([] { circuit("place npn Q1"); }));
}

TEST_CASE("sequence participants, delay, nesting, level, bias and time") {
    auto d = sequence("instance Client\n  thread Worker\n  spacing 80\n  style boxed\n  "
                      "bias Worker 8\n  Client => Worker: start\n  time t0\n  level 1\n  "
                      "Worker ~> Client: later\n  opt outer\n  loop inner\n  "
                      "Worker -> Worker: tick\n  end\n  end\n  return: done");
    const auto& ink = d.blocks.at(1).text;
    CHECK(ink.find("Client") != std::string::npos);
    CHECK(ink.find("Worker") != std::string::npos);
    CHECK(ink.find("later") != std::string::npos);
    CHECK(ink.find("t0") != std::string::npos);
    CHECK(ink.find("loop inner") != std::string::npos);
    CHECK(sequence("style plain\n  A -> B: hi").blocks.at(1).text.find("hi") != std::string::npos);
    CHECK(sequence("seq order\n  A -> B: first\n  end\n  ref other\n  A -> B: again\n  end")
              .blocks.at(1)
              .text.find("seq order") != std::string::npos);
    CHECK(rejects([] { sequence("return: none"); }));
    CHECK(rejects([] { sequence("A => B: open"); }));
    CHECK(rejects([] { sequence("spacing 10\n  A -> B: x"); }));
    CHECK(rejects([] { sequence("bias A 40\n  A -> B: x"); }));
    CHECK(rejects([] { sequence("opt hit\n  A -> B: x"); }));
    CHECK(rejects([] { sequence("instance Client\n  instance Client\n  Client -> Client: x"); }));
    CHECK(sequence("Client ->! : drop\n  !-> Cache : arrive").blocks.at(1).text.find("drop") !=
          std::string::npos);
    CHECK(sequence("Client -> Cache: one\n  level -1\n  Cache -> Client: two")
              .blocks.at(1)
              .text.find("two") != std::string::npos);
    CHECK(sequence("instance Cache\n  !=> Cache: boot\n  return: ready")
              .blocks.at(1)
              .text.find("boot") != std::string::npos);
}

TEST_CASE("timing slots, repeats, groups, marks, overlays and inline form") {
    auto d = timing("arrows\n  CLK: 4C\n  DAT: U T =A5= G\n  AUX: hlhl 01");
    CHECK(d.blocks.at(1).text.find("A5") != std::string::npos);
    auto meta = timing("meta P 01\n  A: PPPP");
    CHECK(meta.blocks.size() == 2);
    auto marks = timing("A: 0101\n  mark A 1 rise\n  overlay A: 00XX");
    CHECK(marks.blocks.at(1).text.find("rise") != std::string::npos);
    auto either = timing("uncertain\n  A: 0?1?");
    CHECK(either.blocks.size() == 2);
    auto inline_wave = compile("@import sequence\n@timing 01XZ");
    CHECK(inline_wave.blocks.at(1).text.find("W") != std::string::npos);
    CHECK(timing("A: UTMGSD").blocks.size() == 2);
    auto hidden = timing("nogrid\n  CLK: 0101\n  DAT: 1010");
    auto ruled = timing("CLK: 0101\n  DAT: 1010");
    CHECK(hidden.blocks.at(1).text.find("grid") == std::string::npos);
    CHECK(ruled.blocks.at(1).text.find("grid") != std::string::npos);
    CHECK(timing("CLK: 3.2H 0.8L\n  DAT: 1.6H 2.4L").blocks.at(1).text.find("CLK") !=
          std::string::npos);
    CHECK(rejects([] { timing("A: 01Y0"); }));
    CHECK(rejects([] { timing("A: 10\n  B: 0"); }));
    CHECK(rejects([] { timing("A: {01"); }));
    CHECK(rejects([] { timing("A: 01\n  mark B 0 x"); }));
    CHECK(rejects([] { timing("A: XZXZXZXZXZXZXZXZX"); }));
}
