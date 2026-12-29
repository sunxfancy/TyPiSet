@import tables
@article
# Reporting Measurements at Different Scales
@author Instrumentation Notes

## Calibration

The values in [#runs] have different numbers of digits before and after the decimal point. The final column reports absolute error.

@table #runs Calibration readings
  widths: 6*,auto,auto
  Trial | Measurement | Error
  Baseline response | 123456.7 | 0.0025
  Corrected response | 1.234567 | 0.015
  Reference check | 123.45 | 0.003

## Interpretation

Read each column vertically. Decimal alignment makes the difference in scale apparent without rounding the individual readings.
