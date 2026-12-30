@import align
@article
@page 595 842 50 1 12

# Grouped Equations
@author Algebra Notes

## Unaligned group
The rows in [#pair] share a number family and stay centred.

@gather #pair Energy and momentum
  #energy E = m c^2
  p = m v

## Multiple alignment points
The two relations in [#grid] line up on both equals signs.

@alignat #grid Two columns
  x &= 1 & y &= 2
  xx &= 3 & yy &= 4

## Custom tags and subnumbers
A custom tag can replace the automatic number. Subequations use letter suffixes.

@tags left

@gather #named Named relation
  a + b = c \tag{Sum}

@subequations #parts Split identity
  #parta u = 1
  v = 2

## Matrices, cases and operators
The matrix, the piecewise rule and the operator name are document commands.

@matrix pmatrix Rotation
  \cos\theta & -\sin\theta
  \sin\theta & \cos\theta

@cases Absolute value
  x & x \ge 0
  -x & x < 0

@operatorname rank A

@mathtext if and only if

@diagram Square
  A -> B
  v . v
  C -> D
