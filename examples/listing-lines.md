@import listings
@article
# Estimating a Running Mean
@author Streaming Methods

## Implementation

The update in [#mean:103] uses the previous mean and one new observation. The [return statement](#mean:104) passes the estimate to the caller.

:::code #mean [lines=2-6 start=100 highlight=103] Incremental average
#include <cstddef>
double update(double mean, double sample, int count) {
    // count includes the new observation.
    mean += (sample - mean) / count;
    return mean;
}
:::

For a positive count, [#mean] needs constant storage. At count one, the estimate equals the first sample.
