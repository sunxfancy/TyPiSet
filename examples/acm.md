@import figures
@import tables
@import listings
@article

# Preserving a Narrow Peak in a Small Plot
@author Noor Patel and Lin Wu
@affiliation Visualization Lab, Example University, Bristol, United Kingdom
@affiliation noor.patel@example.org, lin.wu@example.org
@abstract A plot can lose its most important sample when reduced to a narrow column. We examine a synthetic Gaussian pulse whose center lies between evenly spaced samples. An interval two scale units wide loses 39 percent of the peak when reduced to its endpoints. Retaining the minimum and maximum in each display interval recovers the peak on this trace. We give the exact sampling schedule and a short implementation so that the comparison can be repeated.
@keywords time series, visualization, downsampling, reproducibility

<concepts><label>CCS Concepts.</label> Human-centered computing: Visualization techniques.</concepts>

<publication><label>ACM Reference Format.</label> Noor Patel and Lin Wu. Preserving a Narrow Peak in a Small Plot. Demonstration manuscript, Example University.</publication>

## Introduction {#intro}

An overview plot often has fewer horizontal pixels than the number of observations in a recording. A reader looking for a short event can easily overlook a peak when the display takes a single observation from each interval. Detecting extreme values and estimating a trend place different demands on the reduction method.

The design of a visualization starts with the reader's task [@munzner]. We choose a concrete task here. Given a plot of a nonnegative signal, estimate its largest recorded value. This objective admits a simple numerical check before any pixels are drawn.

@figure #profile A bell-shaped signal with a single central maximum
  profile.png | width=96% | caption=bottom

The smooth central feature in [#profile] illustrates the kind of signal we study. The figure provides visual context. All numerical results below come from the analytic function in [#data].

## Method {#data}

### Test signal

We generate a pulse of unit height at $x=0$ with a positive scale parameter $\sigma$. The signal is symmetric, so the value at either endpoint of a centered interval of width $w$ is the same.

$$
f(x)=\exp\left(-\frac{x^2}{2\sigma^2}\right)
$$

We set $\sigma=1$ and sample the closed interval from $-4$ to $4$ in increments of $1/8$. This gives 65 observations, including the maximum. For each width we center the test interval on the origin. Both endpoints belong to the sample grid.

### Reduction policies

The endpoint policy keeps the first and last observations. The extrema policy keeps the smallest and largest values and records their original positions. Both policies retain at most two points per interval. Preserving order avoids drawing a peak before a trough when the original data showed the reverse.

:::code #extrema Ordered extrema in Python
def extrema(values):
    ids = range(len(values))
    at = values.__getitem__
    lo = min(ids, key=at)
    hi = max(ids, key=at)
    return sorted({lo, hi})
:::

The input to [#extrema] must be nonempty and contain only finite values. Ties resolve to the first matching index. A constant interval consequently returns just one index.

## Evaluation

We define peak loss as one minus the largest retained value. For the endpoint policy the loss in the central interval is $1-f(w/2)$. For the extrema policy the largest retained observation is always the original peak. The distinction matters even when the underlying function is smooth.

@table #loss Peak loss on the central interval
  widths: *, 2*, 2*
  Width | Endpoints | Extrema
  0.5   | 3.08%     | 0.00%
  1.0   | 11.75%    | 0.00%
  2.0   | 39.35%    | 0.00%
  4.0   | 86.47%    | 0.00%

For a width of two, [#loss] gives a retained endpoint amplitude of approximately 0.607. A user looking for peaks above 0.8 would miss the event. The extrema policy retains the original sample at the center and therefore passes the same threshold test.

### Inspecting the profile

@panels #halves Two crops of the source illustration
  profile.png | #rise Rising side | crop=0,0,420,248
  profile.png | #fall Falling side | crop=420,0,420,248

The slopes in [#rise] and [#fall] have opposite signs. An interval confined to one of these monotone regions has its extrema at the endpoints. Only an interval that contains a turning point can distinguish the policies on this signal.

## Discussion

The worst phase for endpoint sampling places the event midway between retained endpoints. Moving the peak onto a boundary removes the discrepancy. A benchmark that always aligns peaks with boundaries would therefore hide the error seen in [#loss].

The pixel grid introduces another source of loss. A renderer may quantize nearby amplitudes to the same row or cover a local maximum with a thick stroke. The peak test compares data values before rasterization. A separate perceptual study would be needed to characterize visible differences [@cleveland].

## Conclusion

Retaining extrema preserves a sampled maximum at the same point budget as endpoint sampling on the synthetic pulse. The method can still discard a secondary peak or distort the apparent duration of an event. Applications that depend on timing should evaluate those errors independently.

## Data availability {#data-availability}

The pulse is synthetic. All inputs are specified in [#data]. See [#app-reproduce] for the calculation and [#app-check] for a numerical check.

## Reproduction {#app-reproduce}

To reproduce each row, form all samples in the centered interval including both endpoints. Run [#extrema] on the resulting array. Compute the loss separately for each policy, multiply by 100 and round only the final percentage to two decimal places. The accompanying image is unnecessary for this calculation.

## Numerical check {#app-check}

At width two, the two endpoints have the same amplitude. Subtracting 0.60653066 from one gives a loss of 0.39346934, or 39.35 percent after rounding.

@ref munzner Tamara Munzner. 2014. Visualization Analysis and Design. CRC Press, Boca Raton, FL, USA.
@ref cleveland William S. Cleveland and Robert McGill. 1984. Graphical perception: Theory, experimentation, and application to the development of graphical methods. Journal of the American Statistical Association 79, 387 (1984), 531-554.
