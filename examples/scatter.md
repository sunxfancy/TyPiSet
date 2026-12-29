@import tables
@import charts
@article
# Sampling an Irregular Time Series
@author Instrumentation Notes

## Observations

The sensors were read more frequently during the initial rise. In [#signal], horizontal distances represent elapsed time in seconds. The vertical axis shows voltage in volts.

@table #samples Sensor readings
  Time | Probe A | Probe B
  0 | 0.2 | 0.1
  1 | 0.8 | 0.5
  2 | 1.4 | 1.1
  5 | 2.1 | 1.9
  10 | 2.4 | 2.4

@scatter #signal Voltage versus time
  from #samples: Time -> Probe A, Probe B

## Residuals

The signed differences below use the same sampling times. The readings converge at the last observation.

@scatter #difference Probe A minus probe B (V) versus time (s)
  0 0.1
  1 0.3
  2 0.3
  5 0.2
  10 0
