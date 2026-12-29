@article
@page 595 842 50 1 12
@page 280 540 20 1 11

# Bounds from Squares
@author Mathematical Notes

## Two real numbers

@theorem #square Nonnegative squares
  For each real number $t$, we have $t^2 \ge 0$.

@proof
  If $t$ is nonnegative, then both factors in $t^2$ are nonnegative.

  Otherwise $-t$ is positive and its square equals the square of $t$.

@lemma #product Product bound
  For real $a$ and $b$, we have $2ab \le a^2+b^2$.

@proof By subtraction
  Apply [#square] to the difference of the two numbers.
  $$
  a^2+b^2-2ab=(a-b)^2 \ge 0.
  $$

## Three real numbers

@theorem #sum Sum of pairwise products
  For real $a$, $b$ and $c$, we have $ab+bc+ca \le a^2+b^2+c^2$.

@proof Using [#product]
  Add the bounds for the three pairs and divide by two.
  \[ ab+bc+ca \le a^2+b^2+c^2. \]

Equality in [#sum] holds exactly when all three numbers are equal.
