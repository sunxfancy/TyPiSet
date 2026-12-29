@import tables
@import charts
@article
# Comparing Batch Processing Times
@author Systems Notes

## Timing summary

In [#timing], the two columns under each implementation give the median and the 95th percentile in milliseconds. The final column reports the ratio of the two medians.

@table #timing Runtime and speedup
  widths: *,*,*,*,*,auto
  groups: Input | Serial | > | Parallel | > | Ratio
  Batch | P50 | P95 | P50 | P95 | Speedup
  16 | 2.0 | 2.3 | 2.5 | 2.8 | 0.80
  32 | 4.0 | 4.6 | 3.2 | 3.7 | 1.25
  64 | 8.0 | 9.1 | 4.0 | 4.3 | 2.00
  128 | 16.0 | 17.2 | 6.4 | 7.1 | 2.50

## Relative performance

The crossover occurs between batches of 16 and 32. The chart uses the speedup column of [#timing].

@bars #speed Speedup by batch size
  from #timing: Batch -> Speedup
