@article
@page 595 842 50 1 12
@page 280 540 20 1 11

# Finding the First Match
@author Algorithms Notes

## Search invariant

The loop in [#search] keeps the insertion point between low and high.
At [#discard] the comparison rules out every index through mid.

@algorithm #search First occurrence
  in: sorted array A and key k
  out: first index of k, or -1
  low = 0, high = length(A)
  #loop while low < high
    mid = floor((low + high) / 2)
    if A[mid] < k
      #discard low = mid + 1
    else
      // Keep mid: an earlier copy may exist.
      #keep high = mid
  if low < length(A)
    if A[low] == k
      #found return low
  return -1

The update at [#keep] retains a possible match. Both branches shorten the interval, so [#loop] terminates. The equality check before [#found] distinguishes a match from an insertion point.
