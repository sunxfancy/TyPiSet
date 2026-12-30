@import figures
@article
@page 595 842 50 1 12

# Figure options

@figure #draft [draft] Draft placeholder
  profile.png | width=45%

@figure #turn [angle=25 origin=c] Gentle rotation
  profile.png | width=50% | alt=Rotated Gaussian profile

@figure #mark Vector mark
  mark.svg | width=40%

@panels #pair [format=A] Halves
  profile.png | #left
  profile.png | #right Right half

@listoffigures
