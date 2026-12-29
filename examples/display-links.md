@import align
@article
# Distance Under Constant Acceleration
@author Mechanics Notes

## A stopping distance

Use [#motion] to eliminate time from the [displacement law](#distance). The result in [#stop] gives the distance traveled before the object stops.

$$v(t)=v_0-at\label{motion}$$

For an initial speed $v_0>0$ and constant deceleration $a>0$, the stopping time is $T=v_0/a$. Integrating \eqref{motion} gives

\[
s(t)=v_0t-\frac{1}{2}at^2
\label{distance}
\]

## Effect of speed

Substitute $T$ into [#distance] and simplify.

@align
  s(T) &= v_0^2/a-v_0^2/(2a) \notag
  &= v_0^2/(2a) \label{stop}

By \eqref{stop}, doubling the initial speed quadruples the stopping distance at fixed deceleration.
