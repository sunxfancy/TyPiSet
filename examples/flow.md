@article
@page 595 842 52 1 12
@page 280 540 20 1 12

# Approximating a Bell Curve Near Its Peak
@author TyPiSet   /   Numerical Methods
@affiliation Technical Note 03
@abstract A short polynomial captures the shape of a bell curve near its peak. We compare the approximation with the exact function at four points and examine how the error changes with distance from the origin.
@keywords Taylor expansion, Gaussian profile, approximation error

## A local model

Consider the even function $g(x)=e^{-x^2}$. Substituting $-x^2$ into the exponential series and retaining terms up to degree sixteen gives the polynomial in \eqref{eq:p}.

$$
P_{16}(x)=1-x^2+\frac{x^4}{2!}-\frac{x^6}{3!}+\frac{x^8}{4!}-\frac{x^{10}}{5!}+\frac{x^{12}}{6!}-\frac{x^{14}}{7!}+\frac{x^{16}}{8!}
\label{eq:p}
$$

The alternating signs matter. For $|x|\leq 1$ the magnitude of each successive term decreases, so the first omitted term bounds the error.

## Comparison

![Exact profile (blue) and degree-sixteen polynomial (orange) on the interval from -1.75 to 1.75. The curves separate near the endpoints.](profile.png)

| Position $x$ | Exact $g(x)$ | Model $P_{16}(x)$ |
| --- | --- | --- |
| 0.00 | 1.000000 | 1.000000 |
| 0.50 | 0.778801 | 0.778801 |
| 1.00 | 0.367879 | 0.367882 |
| 1.50 | 0.105399 | 0.108713 |

## Interpretation

Near zero the two functions agree to six decimal places. Farther from the origin, the approximation overshoots the true curve. The table reports rounded values, so equal entries do not imply exact equality.