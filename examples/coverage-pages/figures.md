@import figures
@article
@page 700 900 50 1 12

# Figures coverage

@captionsetup [justification=justified style=ruled font=small labelfont=bf labelsep=period]

@figure #plain Natural figure
  profile.png | width=40%

@figure #hang [style=hang] Hanging caption style with enough words that the caption wraps onto a second line and the continuation indents past the label
  profile.png | width=40%

@figure #h60 Height sixty
  profile.png | height=60pt

@figure #th60 Total height sixty
  profile.png | totalheight=60pt

@figure #wpt Absolute width
  profile.png | width=120pt

@figure #sc Natural scale
  profile.png | scale=0.4

@figure #wp Width percent
  profile.png | width=40%

@figure #oc Origin centre
  profile.png | width=40% | angle=25 | origin=c

@figure #ol Origin left
  profile.png | width=40% | angle=25 | origin=left

@figure #draft [draft] Draft box
  profile.png | width=40%

@figure #page PDF page two
  pages.pdf | width=40% | page=2

@figure #alt Alternative text
  profile.png | width=30% | alt=Gaussian profile | actualtext=Profile curve

@figure #svg Vector mark
  mark.svg | width=30%

@figure #trim Trimmed view
  profile.png | width=40% | trim=40,20,40,20 | clip

@figure #just [align=justified] A long justified caption that should wrap onto more than one line when the measure is narrow enough to force a second line of caption text
  profile.png | width=50%

@panels #pair [format=A subcaptions=top columns=2] Panel captions above
  profile.png | #left Left half
  profile.png | #right Right half

@panels #nosub [nosubcaption] Hidden panel labels
  profile.png | #n1 Hidden one
  profile.png | #n2 Hidden two

See [#left] and [#n1].

@subfloat #solo Solo panel
  profile.png | #solo-a Solo | width=30%

@captionof figure Outside the float

@captionof listing Published listing caption

@captionof algorithm Sorting steps in linear time

@listoffigures
