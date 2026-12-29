@import align
@import tables
@import algorithms
@import charts
@article

# Sizing a Sensor Buffer for Periodic Radio Access
@author Mira Rao
@affiliation Embedded Systems Group, Example Institute
@affiliation Portland, OR, USA
@affiliation mira.rao@example.org
@author Eli Chen
@affiliation Network Systems Lab, Example College
@affiliation Austin, TX, USA
@affiliation eli.chen@example.org
@abstract A sensor that uploads data in bursts needs enough memory to survive a missed radio slot. We derive a capacity bound for periodic sampling, then check it against four deterministic traces. At a sampling period of 5 ms and a slot interval of 40 ms, tolerating two consecutive misses requires 24 records. A trace with a third miss exposes the precise point of failure. The calculation separates payload storage from implementation overhead.
@keywords embedded systems, buffer sizing, periodic sampling, radio scheduling

## INTRODUCTION {#intro}

A battery-powered sensor can keep its radio asleep while a timer collects samples. The first lost contact then leaves a full interval of samples in memory. Estimating buffer capacity from the average transmission rate overlooks this burst.

Deterministic traffic bounds give a useful way to reason about a finite queue [@calculus]. We study the restricted case of a single periodic producer. This allows an engineer to calculate an exact record count without estimating a probability of packet loss.

## SYSTEM MODEL

### Timing assumptions

The producer writes a record every $T$ milliseconds, beginning at time zero. A receiver offers a service slot every $S$ milliseconds, beginning at time $S$. A successful slot drains the queue immediately. At a shared timestamp the drain occurs before the next write.[^clock] A write at a drain timestamp belongs to the following interval.

Let $m$ be the maximum number of consecutive missed slots. With $B$ payload bytes per record, [#bounds] gives the longest interval, the required record count and the byte budget.

@align #bounds Capacity bounds
  #delay D = (m+1)S
  #count N &= \left\lceil D/T \right\rceil
  #memory M = BN

### Tightness

@theorem #capacity Minimum safe capacity
  A queue with $N$ usable records suffices for every admissible trace. Some admissible trace fills all $N$ records.

@proof
  Consecutive writes are separated by $T$. A half-open interval of length $D$ contains at most the number of writes in [#count]. Starting a write at the left endpoint and missing the next $m$ slots attains the bound.

## DESIGN PROCEDURE

Integer division gives the ceiling without a floating-point conversion. We use [#size] with positive timing values in the same unit. The products must fit the selected integer type. The count describes usable slots, so a ring buffer that reserves one slot to distinguish full from empty needs an additional record [@algorithms].

@algorithm #size Compute the payload budget
  in: T, S, m, B
  out: payload bytes
  D = (m + 1) * S
  N = 1 + floor((D - 1) / T)
  return B * N

## TRACE CHECK {#check}

We set $T=5$ ms, $S=40$ ms and $B=12$ bytes. Each synthetic trace begins with an empty queue. We suppress the requested number of slots, then drain at the next one. The last write before a successful slot gives the high-water mark.

@table #traces Peak occupancy by missed slots
  Misses | Gap (ms) | Records | Bytes
  0      | 40       | 8       | 96
  1      | 80       | 16      | 192
  2      | 120      | 24      | 288
  3      | 160      | 32      | 384

The points in [#peaks] come directly from [#traces]. Each extra missed slot adds eight records. For two misses, a 288-byte payload buffer is exactly full after the sample at 115 ms. The service at 120 ms frees all records before the next sample.

@bars #peaks Usable records required
  from #traces: Misses -> Records

### Failure outside the bound

If the third slot is also lost, the write at 120 ms finds no free record. A drop-newest policy discards eight records before the next drain. A drop-oldest policy instead erases the first 40 ms of the trace. The same memory budget therefore produces different gaps in the reconstructed signal.

## LIMITATIONS

The result assumes an instantaneous drain. A receiver with a bounded transfer rate may leave a backlog even after a successful contact. Timer drift can also shorten the minimum distance between writes. Both effects require a revised arrival or service bound.

## CONCLUSION

The slot schedule determines a reproducible queue limit for this model. The bound in [#capacity] provides a direct test for a proposed memory allocation. A deployment must budget separately for metadata, alignment and synchronization.

## ACKNOWLEDGMENTS {#acknowledgments}

We thank the Example University radio lab for reviewing the trace under project DemoGrant42.

[^clock]: The timestamps use a single device clock. No synchronization between radios is assumed.

@ref calculus J.-Y. Le Boudec and P. Thiran, Network Calculus: A Theory of Deterministic Queuing Systems for the Internet. Berlin, Germany: Springer, 2001.
@ref algorithms T. H. Cormen, C. E. Leiserson, R. L. Rivest, and C. Stein, Introduction to Algorithms, 4th ed. Cambridge, MA, USA: MIT Press, 2022.
