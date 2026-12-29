@import units
@import tables
@article
@page 595 842 50 1 12
@page 280 540 20 1 11

# Measuring a Voltage Reference
@author Instrumentation Notes

## Readings
The two notations in [#voltage] describe the same voltage and absolute uncertainty. The final zero in the reading is significant.

@measure #voltage Reference voltage
  12.340(15) V
  12.340 +/- 0.015 V

@measure #current Load current
  1.234(5)e-3 A

## Range checks
The sweep below uses illustrative data. Each row reports the indicated voltage and its absolute uncertainty.

@table #sweep Range sweep
  Range | Voltage (V) | Error (V)
  Low   | 0.9952      | 0.0004
  Mid   | 5.013       | 0.003
  High  | 12.340      | 0.015
  Max   | 100.02      | 0.12

The current in [#current] can also be expressed in milliamperes.

@convert 1.234e-3 A -> mA
