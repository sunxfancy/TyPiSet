@article
@cite-style numeric
# Making a Peak Visible
@author Methods Notes
@abstract A plot and a short caption show how to connect a visual result to a formula, a reading note and its source material.

## Sampling {#samples}

Let the sampling interval be $h$ and let $i$ count samples from zero. Each plotted point uses the time coordinate

$$t_i = ih \label{time}$$

![A narrow peak over $[0,1)$ on the grid in \eqref{time}. See [§samples] for the sampling rule and [@knuth1984] for the approach to explaining an algorithm.](profile.png) {#wide-trace}

## Interpretation

The trace in [#wide-trace] shows why the largest sample in a short interval matters. A plot can hide a peak when it keeps only the first point in that interval.
