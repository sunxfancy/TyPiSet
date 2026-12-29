@import tables
@article
# Comparing Readings Across Scales
@author Measurement Notes

## Instrument output

The instrument reports signed offsets and dimensionless gain. In [#readings], digits in parentheses give the uncertainty in the last reported places of the mantissa.

@table #readings Readings before and after adjustment
  widths: 4*,auto,auto
  Stage | Offset (V) | Gain
  Initial | -12.30(4)e-3 | 1.0025
  Zero check | +0.1E-6 | 1
  Reference | 7e-5 | 0.999(2)
  Adjusted | 2.500(12)e-6 | 1.0000

## Precision

The trailing zeros record the precision of the reported values. The exponent scales both the mantissa and its uncertainty.
