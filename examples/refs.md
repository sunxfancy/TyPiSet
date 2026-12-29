@article
@page 595 842 50 1 12
@page 280 540 20 1 11

# Bounding a Sample Mean
@author Methods Notes

## Bounds

See [#upper, #lower, #order, #center] for the bounds and their consequence.

@theorem #lower Lower bound
  If every observation is at least $a$, the mean is at least $a$.

@theorem #upper Upper bound
  If every observation is at most $b$, the mean is at most $b$.

@theorem #order Order
  Increasing a single observation cannot decrease the mean.

@lemma #center Centering
  A sample in $[-r,r]$ has a mean in the same interval.

The last statement follows from [#upper, #lower].

## Application

@theorem #shift Translation
  Adding a constant to every observation shifts the mean by that constant.

Compare [#shift, #order] for two ways to change the observations.
