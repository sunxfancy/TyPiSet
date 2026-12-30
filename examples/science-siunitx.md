@import units
@import tables
@article
@page 700 900 48 1 12
# Numbers, Units and Tables
@author Coverage Notes

This page shows parsed numbers, lists products and ranges, angles and durations, SI unit macros and declared units, single and multiple and asymmetric uncertainties, complex quantities, decimal and S columns, locale-specific decimals, grouping, tight spacing, reciprocal power units, and unit conversions.

## Number parsing
Integers, decimals, a leading point, a comma marker and scientific notation are accepted.

@num 123
@num 0.123
@num .5
@num 12,5
@num 3.45d-4
@num -e10
@num 1.2e3
@num 2.5e-3
@num 1.2, 1.4 and 1.5 V
@num 10 to 20 mA

## Lists, products and ranges
Lists, products and ranges apply to numbers and quantities.

@num 1.2, 1.4 and 1.5
@num 10 x 30
@num 10 to 30
@measure Sample batch
  1.2, 1.4 and 1.5 V
  10 x 30 m
  10 to 20 mA

## Angles and durations
A decimal angle, an arc triple, a named duration and a component duration.

@angle 12.5
@angle 1;2;3
@duration 90 min
@duration 1;2;3
@duration 2 h 30 min
@duration 45 s

## Units, macros and new units
Literal products, named macros, prefixes and a declared unit.

@unit kg.m/s
@unit \metre
@unit \gram
@unit \kilo\gram\per\second
@unit \joule
@unit \newton
@unit \pascal
@unit \litre
@unit \farad
@unit \henry
@unit \tesla
@unit \ohm
@unit \watt
@unit \square\metre
@unit \celsius
@unit angstrom
@unit nm
@unit kohm
@unit pm
@unit \percent
@declareunit thou = 0.0254 mm
@unit thou
@qty 1.25 kg
@qty 500 g
@qty 10 x 30 m
@qty 0.5(1) nm
@qty 60 Hz
@qty 12.5 %
@qty 100 pm
@qty 2.5 angstrom
@qty 3.3 MHz
@qty 1.5 kJ
@qty 1.0 eV
@qty 101 kPa
@qty 500 mL
@qty 10 uF
@qty 5.0 T
@qty 1.0 Gy
@qty 12.5 deg
@complexnum 3+4i ohm

## Quantities and uncertainty
Single, multiple, asymmetric and described uncertainties, plus a complex quantity.

@measure Reference
  12.340(15) V
  12.340 +/- 0.015 V
  12.340 ± 0.015 V
  1.2(3)(4) V
  1.25 +0.02 -0.01 V
  4.2 V (rms)
  3+4i ohm
  1.2:0.5 ohm

## Tables
A numeric column aligns on the decimal. An S column rounds and lines up the marker.

@table #sweep Range sweep
  columns: lNN
  Range | Voltage (V) | Error (V)
  Low   | 0.9952      | 0.0004
  Mid   | 5.013       | 0.003
  High  | 12.340      | 0.015

@scol #meter Meter log
  columns: l S[round-mode=places,round-precision=1] N
  Step | Value | Count
  Low  | 1.2   | 2
  High | 12    | 12.50

@scol #sigfig Significant figures
  columns: l S[round-mode=figures,round-precision=2] N
  Reading | Value | Note
  Micro   | 0.00123 | limit
  Kilo    | 12345   | scale

@scol #format Table format
  columns: l S[table-format=2.1] N
  Step | Value | Count
  Low  | 1.23  | 2.0
  High | 12    | 12.5

## Formal table rules
A wide table uses horizontal rules, a partial rule under two columns, and a cell footnote.

@table #runs Formal run log
  width: 90%
  columns: lcr
  firsthead: Run | Base | New
  head: Run | Control | Candidate
  foot: continued | |
  note cal: Calibration sample.
  Run | Base | New
  A[^cal] | 12 | 9
  --- 2-3
  B | 8 | 7

## Localization and printing options
A German decimal, a centred product dot, grouped digits and reciprocal powers.

@sisetup locale=de
@measure Local reading
  12.5 V
@sisetup locale=fr
@measure French reading
  12.5 V
@sisetup locale=zh
@measure Chinese reading
  12.5 V
@sisetup locale=en
@sisetup output-decimal-marker=,
@num 3,14
@sisetup output-decimal-marker=.
@sisetup inter-unit-product=\cdot
@unit kg.m/s
@sisetup tight-spacing=true
@unit kg.m/s
@sisetup tight-spacing=false
@sisetup group-digits=all
@num 12345.678
@sisetup per-mode=power
@unit kg/m/s
@sisetup retain-explicit-plus=true
@num +1.2e3
@sisetup retain-zero-exponent=false
@num 2e0
@convert 1 thou -> mm
