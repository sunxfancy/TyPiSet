@import tables
@article
@page 595 842 50 1 12
@page 280 540 20 1 11

# Batch Processing Benchmarks
@author Systems Lab    /    Sample Data
@abstract These illustrative runs compare twelve workers at six batch sizes. The metric is elapsed time per batch.

## Observations
In [#timings], the short divider within each worker group separates small and large batches. The worker name spans both sets of measurements.

@table #timings Elapsed time by worker
  widths: 80, *, 2*
  Worker | Batch | Time (ms)
  Node 01 |     4 | 3.10
  ^       |     8 | 3.96
  ^       |    16 | 5.68
  ---
  ^       |    32 | 9.50
  ^       |    64 | 17.60
  ^       |   128 | 33.89
  ---
  Node 02 |     4 | 3.12
  ^       |     8 | 3.88
  ^       |    16 | 5.81
  ---
  ^       |    32 | 10.10
  ^       |    64 | 18.76
  ^       |   128 | 35.73
  ---
  Node 03 |     4 | 2.99
  ^       |     8 | 3.92
  ^       |    16 | 6.21
  ---
  ^       |    32 | 10.87
  ^       |    64 | 19.84
  ^       |   128 | 37.32
  ---
  Node 04 |     4 | 2.98
  ^       |     8 | 4.22
  ^       |    16 | 6.79
  ---
  ^       |    32 | 11.57
  ^       |    64 | 20.66
  ^       |   128 | 38.69
  ---
  Node 05 |     4 | 3.24
  ^       |     8 | 4.71
  ^       |    16 | 7.30
  ---
  ^       |    32 | 12.00
  ^       |    64 | 21.27
  ^       |   128 | 40.11
  ---
  Node 06 |     4 | 3.68
  ^       |     8 | 5.12
  ^       |    16 | 7.54
  ---
  ^       |    32 | 12.23
  ^       |    64 | 21.92
  ^       |   128 | 41.78
  ---
  Node 07 |     4 | 4.04
  ^       |     8 | 5.26
  ^       |    16 | 7.57
  ---
  ^       |    32 | 12.49
  ^       |    64 | 22.82
  ^       |   128 | 43.68
  ---
  Node 08 |     4 | 4.13
  ^       |     8 | 5.20
  ^       |    16 | 7.64
  ---
  ^       |    32 | 13.01
  ^       |    64 | 23.95
  ^       |   128 | 45.58
  ---
  Node 09 |     4 | 4.02
  ^       |     8 | 5.17
  ^       |    16 | 7.96
  ---
  ^       |    32 | 13.75
  ^       |    64 | 25.08
  ^       |   128 | 47.24
  ---
  Node 10 |     4 | 3.95
  ^       |     8 | 5.40
  ^       |    16 | 8.52
  ---
  ^       |    32 | 14.50
  ^       |    64 | 25.97
  ^       |   128 | 48.66
  ---
  Node 11 |     4 | 4.13
  ^       |     8 | 5.86
  ^       |    16 | 9.07
  ---
  ^       |    32 | 15.01
  ^       |    64 | 26.62
  ^       |   128 | 50.03
  ---
  Node 12 |     4 | 4.54
  ^       |     8 | 6.32
  ^       |    16 | 9.39
  ---
  ^       |    32 | 15.28
  ^       |    64 | 27.23
  ^       |   128 | 51.62
