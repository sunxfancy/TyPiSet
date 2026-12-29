@import algorithms
@import tables
@import charts
@import flow
@article
@page 595 842 50 1 12
@page 280 540 20 1 11

# Choosing a Batch Size
@author Systems Lab    /    Methods Note
@abstract We compare four batch sizes using illustrative measurements. The latency budget is 15 ms per batch.

## Selection rule
We keep the fastest configuration that meets the latency budget. See [#runs] for the measured values.

@algorithm #select Select a configuration
  in: runs, budget
  out: best feasible run
  best = none
  for run in runs
    if run.latency <= budget
      best = faster(best, run)
  return best

@table #runs Benchmark results
  Batch | Time (ms) | Items/s
  8     | 5         | 1600
  16    | 8         | 2000
  32    | 12        | 2667
  64    | 24        | 2667

@bars #rate Throughput by batch size (items/s)
  from #runs: Batch -> Items/s

## Latency and decision
Throughput levels off in [#rate]. The largest batch doubles latency without increasing throughput.

@line #latency Latency by batch size (ms)
  from #runs: Batch -> Time (ms)

@flow #decision Screening a run
  Measure -> In budget?
  In budget? -> Yes: Compare speed -> Record result
  In budget? -> No: Reject run -> Record result

## Result
Applying [#select] to [#runs] selects a batch of 32. At 12 ms it retains 3 ms of headroom.
