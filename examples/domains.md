@import stats
@article
@set theorem label=Result
# Bounds on Frame Time
@author Research Notes
@abstract We study a simple bound for small latency samples.

## Method {#method}
We use [#bound] to check the measurements in [#timing].

@theorem #bound Mean bound
  For observations $x_i$ with maximum $M$, their mean is at most $M$.

This is the second paragraph of the first section. The result above does not count as a paragraph.

@proof
  Sum the inequalities $x_i \le M$ and divide by the number of observations.

<note class="practical" ref="units" label="Unit convention">
Use milliseconds throughout. Record one value per frame.
</note>

## Evaluation {#evaluation}
The procedure follows [#method]. See also [@knuth].

@algorithm #measure Collect frame times
  in: A list of frames
  - For each frame
    - Record the elapsed time
  - Report the arithmetic mean

@stats.sample #timing Frame time
  ms: 10, 12, 14, 16

The sample satisfies [#bound]. The <term>maximum</term> is 16 ms.
@ref knuth D. E. Knuth. The Art of Computer Programming.
