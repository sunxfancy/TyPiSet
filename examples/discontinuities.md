@import plot
@article
# Reading Discontinuous Functions
@author Numerical Methods

## Vertical asymptotes

In [#poles] the tangent has two poles. The dashed sine remains continuous throughout the interval. The vertical range clips the branches at the frame.

@plot #poles Tangent and sine
  x: -pi..pi
  y: -4..4
  tan(x)
  exclude: -pi/2, pi/2
  sin(x)

## A jump between samples

The second function takes only two values. The jump occurs between sample positions. A connecting line would imply intermediate values that the function never takes.

@plot #jump A shifted sign function
  x: -1..1
  y: -2..2
  (x-0.003)/abs(x-0.003)
