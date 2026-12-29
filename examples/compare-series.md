@import tables
@import charts
@article
# Batch Size and Processing Time
@author Systems Notes

## Latency by implementation

Each timing in [#times] is in milliseconds. The median and the upper tail both favor parallel execution from a batch size of 32 onward.

@table #times Runtime percentiles
  groups: Input | Serial | > | Parallel | >
  Batch | P50 | P95 | P50 | P95
  16 | 2.0 | 2.3 | 2.5 | 2.8
  32 | 4.0 | 4.6 | 3.2 | 3.7
  64 | 8.0 | 9.1 | 4.0 | 4.3
  128 | 16.0 | 17.2 | 6.4 | 7.1

## Comparing the distributions

The paired bars in [#median] compare typical runs. The lines in [#tail] show how the upper tail changes across the same four workloads.

@bars #median Median runtime (ms)
  from #times: Batch -> Serial.P50, Parallel.P50

@line #tail 95th percentile runtime (ms)
  from #times: Batch -> Serial.P95, Parallel.P95
