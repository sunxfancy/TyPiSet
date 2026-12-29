@import listings
@article
# Combining Measurements from Independent Sensors
@author Streaming Methods

## Combining partial results

Each worker stores the number of samples, the mean and the sum of squared deviations. The correction in [#wide-merge:9] accounts for the difference between two local means.

:::code #wide-merge [highlight=9] Merge two summaries
struct Stats { double count, mean, m2; };

Stats merge(Stats left, Stats right) {
    if (left.count == 0) return right;
    if (right.count == 0) return left;
    const double total = left.count + right.count;
    const double delta = right.mean - left.mean;
    const double mean = left.mean + delta * (right.count / total);
    const double correction = delta * delta * (left.count / total) * right.count;
    return {total, mean, left.m2 + right.m2 + correction};
}
:::

## Interpretation

If the two sensors report identical means, the correction vanishes. Otherwise, simply adding their squared deviations understates the variation in the combined sample.

With more than one observation, divide the merged sum of squared deviations by the combined count minus one to obtain the sample variance.
