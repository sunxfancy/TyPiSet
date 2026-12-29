@import tables
@article
# Comparing Error Measures
@author Numerical Methods

## Metrics

Let $e_i$ denote the residual for observation $i$. The metrics in [#errors] summarize different aspects of the same sample.

@table #errors Error measures
  widths: 6*,auto,auto
  Metric | Definition | Unit
  Mean absolute error | $\frac{1}{n}\sum_{i=1}^{n}\lvert e_i\rvert$ | m
  Mean squared error | $\frac{1}{n}\sum_{i=1}^{n}e_i^2$ | $\mathrm{m}^2$
  Maximum absolute error | $\max_i \lvert e_i\rvert$ | m

## Choosing a metric

Squaring gives larger errors more weight. The maximum records the worst observation, while the mean absolute error retains the original unit.
