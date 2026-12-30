@import align
@article
@page 700 900 48 1 12
# Displayed Equations and Math Features
@author Coverage Notes

This page shows numbered displays, multline and split layouts, gather and align systems, alignat and flalign pairs, left and custom equation tags, subequations, matrix and cases families, operator names with limits, math text, math font samples, and a commutative diagram.

## Single equations and numbering
A labelled display is numbered. An unnumbered display uses the starred form.

$$
E = mc^2 \label{einstein}
$$

$$
a^2 + b^2 = c^2
$$

$$
\boxed{F = m a}
$$

The energy relation is \eqref{einstein}. Display \ref{einstein} names the same equation. Intermediate rows can drop the number.

@align
  S = X+Y \notag
  #moment E[S^2] = E[X^2] + 2E[XY] + E[Y^2]
  F = m a \nonumber

## Math fonts
Blackboard bold, fraktur, calligraphic, bold, italic, sans, typewriter and bold symbol letters appear on one display.

@mathfont #mathfont Math font
  mathbb RNZ
  mathfrak g
  mathcal L
  mathbf v
  mathit x
  mathsf T
  mathtt C
  boldsymbol \alpha

## Split without alignment
The first line sits left, a middle line is centred, and the last line sits right.

@multline Long expansion
  a + b + c + d + e + f + g
  + h + i + j + k
  + l + m = n

## Split with alignment
A split display keeps one number and one alignment axis.

@split #hc Coupled energy
  H_c &= \frac{1}{2n}\sum_{l=0}^{n}(-1)^l(n-l)
    &\quad + \prod_{i=1}^{p} n_i
    &= g + h

## Unaligned and aligned groups
Gathered rows stay centred. Aligned rows share one relation axis. An interjection keeps the group together.

@gather #pair Energy and momentum
  #energy E = m c^2
  p = m v
  \intertext{and}
  F = m a \notag

Energy is \eqref{energy}.

@align #motion Equations of motion
  #vel v(t) &= v_0 + at
  x(t) &= x_0 + v_0 t + \frac{1}{2}at^2

The velocity law is \eqref{vel}.

@align #tagged Custom tag on a row
  v &= v_0 + a t \tag{M}
  x &= x_0

@align #break Align intertext
  x &= 1
  \intertext{therefore}
  y &= 2

@align #starred Starred tag on a row
  a &= b \tag*{star}
  c &= d

## Multiple alignment points
Two equals signs line up independently, and the columns stretch across the line.

@alignat #grid Two columns
  x &= 1 & y &= 2
  xx &= 3 & yy &= 4

@flalign Wide
  a &= b & c &= d
  aa &= bb & cc &= dd

## Tags, custom tags and subnumbers
Left tags, a custom tag, a starred tag and subordinate numbers are all visible.

@tags left

@gather Named relation
  #sumtag a + b = c \tag{Sum}

The custom tag reads \ref{sumtag}.

@gather Starred tag
  p + q = r \tag*{QED}

@tags right

@subequations #parts Split identity
  #parta u = 1
  v = 2

The first subnumber is \ref{parta}.

## Matrices, cases, operators and text
Every matrix delimiter, a small matrix, a dotted row, piecewise cases, operator names with limits, and text inside a formula.

@matrix pmatrix Parentheses
  \cos\theta & -\sin\theta
  \sin\theta & \cos\theta

@matrix bmatrix Brackets
  1 & 0
  0 & 1

@matrix Bmatrix Braces
  a & b
  c & d

@matrix vmatrix Bars
  1 & 2
  3 & 4

@matrix Vmatrix Double bars
  x & y
  z & w

@matrix matrix Plain
  a & b & c
  \hdotsfor{3}

@matrix smallmatrix Inline size
  a & b
  c & d

@cases Absolute value
  x & x \ge 0
  -x & x < 0

@cases dcases Display cases
  f(x) & x > 0
  0 & x \le 0

@operatorname rank A
@operatorname gcd A B
@operatorname lim = Lim limits
  _{n \to \infty}
@operatorname pmod n
@operatorname det A
@operatorname Tr A
@operatorname sup = sup nolimits
  _{x \in S}
@mathtext x = 0 \text{ if and only if } x \ge 0
@mathtext a \stackrel{\mathrm{def}}{=} b

$$
\binom{n}{k} = \frac{n!}{k!(n-k)!}
$$

$$
\sum\limits_{i=1}^{n} i = \frac{n(n+1)}{2}
$$

$$
\sum_{\substack{i \in S \\ j < n}} a_{ij}
$$

$$
\int_0^1 x^2\,dx = \frac{1}{3}
$$

$$
\prod_{k=1}^{n} a_k
$$

$$
\lim_{x \to 0} \frac{\sin x}{x} = 1
$$

## Commutative diagrams
A labelled square uses horizontal arrows and dashed vertical arrows.

@diagram Square
  A @>f>> B
  @VpVV @. @VqVV
  C @>g>> D
