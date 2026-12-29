@import align
@article
# Centering a Random Variable
@author Probability Notes

## Expanding the variance

Let $X$ have a finite second moment and mean $\mu$. Expand the square and apply linearity of expectation.

@align
  V(X) &= E[(X-\mu)^2] \notag
  &= E[X^2]-2\mu E[X]+\mu^2 \notag
  #variance &= E[X^2]-\mu^2

## A bound

Since the square of the mean is nonnegative, \eqref{variance} gives an upper bound.

@align
  V(X) = E[X^2]-\mu^2 \notag
  &\leq E[X^2] \label{bound}

Equality in [#bound] holds exactly when the mean is zero.
