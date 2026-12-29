@import align
@article
# Variance of a Sum
@author Probability Notes

## Expanding the square

Let $X$ and $Y$ be centered random variables with finite second moments. Only the identity used later needs a number.

@align
  S = X+Y \notag
  S^2 = X^2 + 2XY + Y^2 \nonumber
  #moment E[S^2] = E[X^2] + 2E[XY] + E[Y^2]

## Independent variables

Independence makes the middle term in \eqref{moment} vanish.

@align
  E[XY] = E[X]E[Y] \notag
  E[X]E[Y] = 0 \notag

$$V(S) = V(X) + V(Y) \label{variance}$$

The reduction from [#moment] to \eqref{variance} also holds for uncorrelated variables.
