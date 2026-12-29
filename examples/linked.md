@import charts
@article
@cite-style author-year
@page 595 842 55 1 12
@page 280 540 22 1 11

# Reading a Search Algorithm
@author Methods Notes
@abstract A sorted list supports a compact search procedure. This note connects the proof, the pseudocode and a small comparison chart.

## A guide to the argument {#guide}
[+@knuth1984] describes literate programming. Here the reader can move directly from the claims in [#order, #shrink, #stop] to [#search] and [#cost].

@theorem #order Order
  If the middle element is less than the key, every element to its left is also less than the key.

@theorem #shrink Progress
  Each comparison leaves at most half of the array elements in the active interval.

@theorem #stop Termination
  Repeated applications of [#shrink] eventually leave an empty interval at the insertion index.

## Implementation
We use a half-open interval. A failed search returns the insertion index. For background on algorithm analysis, see [@knuth1997].

@algorithm #search Lower bound
  in: sorted array A, key k
  low = 0, high = length(A)
  while low < high
    mid = floor((low + high) / 2)
    if A[mid] < k
      low = mid + 1
    else
      high = mid
  return low

@bars #cost Worst-case comparisons
  7: 3
  15: 4
  31: 5
  63: 6

The bars show comparisons for four array lengths. Return to [#guide] for the proof outline and the discussion of presentation [@knuth1984].
