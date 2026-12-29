@import align
@article
# Bounding a Sampling Error
@author Methods Notes

## A uniform error budget

Suppose each of $n$ measurements differs from its true value by at most $\epsilon$. The triangle inequality bounds the error of the mean without an independence assumption.

@align
  % Individual errors are bounded. Ignore & and \label{unused} here.
  #sample |e_i| \leq \epsilon
  #total \left|\sum_{i=1}^n e_i\right| \leq n\epsilon
  #mean |\bar e| \leq \epsilon % divide both sides by n

The bound in \eqref{mean} is attained when all errors equal the same positive limit. Opposite signs can reduce the observed error.

## Relative tolerance

For a positive reference magnitude $M$, set the tolerance to two percent of that magnitude.

@align
  #scale M > 0
  #limit \epsilon = 0.02 M
  #ratio |\bar e|/M \leq 2\% % relative bound

Together, [#mean] and [#limit] give \eqref{ratio}.
