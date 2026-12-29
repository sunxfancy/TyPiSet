@article

# Comparing Two Estimates of the Same Mean
@author Methods Notes
@abstract A weighted average of two sample means recovers the pooled mean. An unweighted average need not. We derive the difference and check its sign with an example.
@keywords sample mean, aggregation, group size

## Pooling observations

Consider two groups of sizes $m$ and $n$ with means $a$ and $b$. Each observation has the same weight in the combined sample. Averaging the two group means instead gives each group the same weight, regardless of size.

The identity in [#wide-gap] separates the effect of unequal sizes from the effect of unequal means. Both are necessary for a discrepancy.

@theorem #wide-gap Difference between the pooled mean and the mean of means
  For two nonempty groups, subtracting the unweighted mean of the two group means from the pooled mean gives the following identity.
  $$
  \frac{ma+nb}{m+n}-\frac{a+b}{2}
  =\frac{2ma+2nb-(m+n)(a+b)}{2(m+n)}
  =\frac{(m-n)(a-b)}{2(m+n)}.
  $$

@proof #wide-derivation
  Multiply the difference by twice the total sample size. Collecting the coefficients of the two means gives $m-n$ and $n-m$. Divide by the positive multiplier to obtain the claim.

## Numerical check

For three observations of value eight and one observation of value four, the pooled mean is seven. The two means average to six. Substitution into the right side gives one, as expected.

## Interpretation

The larger group pulls the pooled mean toward its own mean. When the group sizes agree, the correction vanishes even if the two means differ.
