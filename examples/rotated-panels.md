@import figures
@article
# Orientation of a Sampled Profile
@author Image Processing Notes

## Comparing scan directions

The same central window of the scan appears in [#forward] and [#reverse]. Both views use the same source coordinates. Turning one view by half a turn gives the other without interpolating the samples.

@panels #scans Vertical scan order
  profile.png | #forward Clockwise | crop=210,0,420,248 | rotate=90 | width=45%
  profile.png | #reverse Counterclockwise | rotate=-90 | width=45% | crop=210,0,420,248

## Checking the axes

In [#inverted] both axes run opposite to their original directions. Pixel values and distances between samples are preserved.

@figure #inverted Half-turn of the central window
  profile.png | crop=210,0,420,248 | rotate=180 | width=65%
