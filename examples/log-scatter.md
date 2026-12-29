@import tables
@import charts
@article
# Scaling a Search Index
@author Systems Notes

## Query cost

In [#signal], equal horizontal distances represent tenfold increases in record count. The vertical axis measures latency in milliseconds on the same logarithmic scale.

@table #samples Illustrative query times (ms)
  Records | Scan | Index
  100 | 0.1 | 0.1
  1000 | 1 | 0.2
  10000 | 10 | 0.4
  100000 | 100 | 0.8
  1000000 | 1000 | 1.6

@scatter #signal Latency versus record count
  scale: log-log
  from #samples: Records -> Scan, Index

## Coverage

The fraction of queries served from cache rises most rapidly in the first two decades.

@scatter #coverage Cache hits (%) versus cache size (KiB, log)
  scale: log-x
  1 0
  10 40
  100 80
  1000 90
  10000 95
