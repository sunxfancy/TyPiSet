@import figures
@article
# Comparing Windows of a Sampled Curve
@author Numerical Methods

## Sampling windows

Compare the full interval in [#full] with the central window in [#central] and the rising edge in [#rise]. The panels use different horizontal scales.

@panels #wide-windows Three windows of the same profile
  profile.png | #full Full interval | width=80%
  profile.png | #central Central region around the maximum of the sampled profile | crop=245,0,350,248 | width=80%
  profile.png | #rise Rising edge | crop=0,0,500,248 | width=80%

## Reading the comparison

The central window magnifies the neighborhood of the peak. Compare heights using the original coordinates rather than the physical size of the printed panels.
