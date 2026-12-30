@import tables
@import charts
@article
# Comparing Runtime Distributions
@author Systems Notes

## Histograms, boxes and stacked bars

[#hist] bins the serial timings. [#box] shows the quartiles. [#stack] stacks the two implementations.

@table #runs Runtime samples
  Trial | Serial | Parallel
  1 | 2.1 | 1.4
  2 | 2.4 | 1.5
  3 | 2.0 | 1.3
  4 | 3.1 | 1.6
  5 | 2.8 | 1.8

@histogram #hist Serial histogram
  xlabel: runtime
  ylabel: count
  from #runs: Trial -> Serial

@boxplot #box Runtime quartiles
  from #runs: Trial -> Serial, Parallel
  legend: Serial, Parallel

@stacked #stack Stacked runtime
  xlabel: trial
  from #runs: Trial -> Serial, Parallel

## Comb, quiver, area and regression

@comb #comb Serial comb
  1: 2.1
  2: 2.4
  3: 2.0
  4: 3.1

@quiver #flow Local slope
  0 0 1 0.4
  1 0.4 1 -0.1
  2 0.3 1 0.2

@area #area Serial area
  from #runs: Trial -> Serial

@scatter #fit Serial versus trial
  fit
  xlabel: trial
  ylabel: ms
  1 2.1
  2 2.4
  3 2.0
  4 3.1
  5 2.8

@bars #err Mean with spread
  Small: 1.2 ± 0.2
  Large: 3.4 ± 0.4
  ylabel: ms
