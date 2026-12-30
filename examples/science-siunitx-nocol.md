@import units
@import tables
@article
@page 700 900 48 1 12
# Numbers, Units and Tables
@author Coverage Notes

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
@unit \kilo\gram\per\second
@unit \square\metre
@unit \celsius
@unit angstrom
@unit nm
@declareunit thou = 0.0254 mm
@unit thou
@qty 1.25 kg
@qty 12.5 %
@qty 12.5 deg

## Quantities and uncertainty
Single, multiple, asymmetric and described uncertainties, plus a complex quantity.

@measure Reference
  12.340(15) V
  12.340 +/- 0.015 V
  1.2(3)(4) V
  1.25 +0.02 -0.01 V
  4.2 V (rms)
  3+4i ohm
  1.2:0.5 ohm

## Tables
A numeric column aligns on the decimal. An S column rounds and lines up the marker.

@table #sweep Range sweep
  Range | Voltage (V) | Error (V)
  Low   | 0.9952      | 0.0004
  Mid   | 5.013       | 0.003
  High  | 12.340      | 0.015

@scol #meter Meter log
  columns: l S[round-mode=places,round-precision=1] N
  Step | Value | Count
  Low  | 1.2   | 2
  High | 12    | 12.50

@scol #format Table format
  columns: l S[table-format=2.1] N
  Step | Value | Count
  Low  | 1.23  | 2.0
  High | 12    | 12.5

## Localization and printing options
A German decimal, a centred product dot, grouped digits and reciprocal powers.

@sisetup locale=de
@measure Local reading
  12.5 V
@sisetup locale=en
@sisetup inter-unit-product=\cdot
@unit kg.m/s
@sisetup group-digits=all
@num 12345.678
@sisetup per-mode=power
@unit kg/m/s
@convert 1 thou -> mm
@sisetup locale=zh
@measure Chinese reading
  12.5 V
@sisetup locale=en
