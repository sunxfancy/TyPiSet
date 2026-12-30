@import tables
@import charts
@article
# Comparing Matched Runs
@author Evaluation Notes

## Shared settings

The first two runs in [#runs] share a configuration. A single value across both latency columns denotes identical readings.

@table #runs Latency in milliseconds
  widths: *,*,auto,*,*
  groups: Configuration | > | Trial | Latency | >
  Host | Mode | Run | Base | New
  Default | > | A | 12 | >
  ^ | ^ | B | 14 | 11
  ---
  CPU | Fast | C | 10 | 8
  CPU | Safe | D | 15 | >
  ---
  Shared | > | E | 9 | 7
  ^ | ^ | F | 8 | 6

## Paired observations

The chart reads both latency columns directly. The bars for each of A and D have equal heights.

@bars #paired Time per run
  from #runs: Run -> Base, New
