@import tables
@article
# Measuring Response Time
@author Systems Notes

## Test conditions

| Parameter | Setting |
| --- | ---: |
| Workers | 4 |
| Runs per batch | 30 |
| Warmup runs | 5 |

## Observations

The median and the upper tail in [#timing] both increase with the batch size. Each value is in milliseconds.

@table #timing Response time by batch size
  widths: 2*,auto,auto
  Batch | Median | P95
  16 | 0.62 | 0.81
  32 | 1.15 | 1.40
  64 | 2.36 | 2.94
  128 | 4.88 | 5.72
  256 | 10.21 | 12.36
  512 | 21.90 | 25.13

## Interpretation

Doubling the batch size approximately doubles the median latency. The gap between the median and the upper tail also grows.
