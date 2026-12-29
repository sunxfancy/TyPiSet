@import tables
@article
# Comparing Timing Variability
@author Measurement Notes

## Repeated trials

Each entry in [#times] gives the sample mean and standard deviation of ten runs. The two implementations use the same input sequence.

@table #times Runtime by workload
  widths: 4*,auto,auto
  Input | Serial (ms) | Parallel (ms)
  Small | 1.24 ± 0.03 | 2.1 ± 0.2
  Medium | 18.0 ± 1.2 | 7.035 ± 0.012
  Large | 142.8 ± 3.01 | 31 ± 1.0

## Interpretation

Parallel execution adds overhead for small inputs. For the largest input, the reduction in mean runtime exceeds the observed spread in either implementation.
