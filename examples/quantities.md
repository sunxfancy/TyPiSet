@import units
@import tables
@article
@page 595 842 50 1 12

# Laboratory Quantities
@author Instrumentation Notes

## Lists, angles and complexes
The readings below use lists, an angle and a complex impedance.

@measure #batch Sample batch
  1.2, 1.4 and 1.5 V
  10 to 20 mA
  12.5 deg
  3+4i ohm
  1.25 +0.02 -0.01 V
  4.2 V (rms)

@unit kg.m/s

@declareunit thou = 0.0254 mm

@sisetup locale=de

@measure #local Local reading
  12.5 V

@table #meter Meter log
  Step | Value
  Low  | 1.2
  High | 12

@scol meter S[round-mode=places,round-precision=1] 2
