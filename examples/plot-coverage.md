@import tables
@import plot
@import charts
@article
@page 595 842 42 1 11

# Plot and chart coverage
@author Numerical Notes

## Axis environment, coordinates and files

[#axis] is an axis environment with a coordinate list. [#file] reads the named sample table. [#expr] evaluates `y^2` on those rows. [#fileTable] uses `file: #samples: Time -> Amplitude` like `from #samples`. [#pts] reads the manuscript sidecar `pts.txt` beside this page. [#ptsraw] plots amplitude from that file without an expression. [#ptsExpr] reads `pts.txt` and applies `y^2`.

@table #samples Oscillator samples
  Time | Amplitude | Current
  0 | 0.10 | 0.02
  1 | 0.80 | 0.11
  2 | 1.10 | 0.18
  3 | 0.70 | 0.09
  4 | 0.20 | 0.03

@axis #axis Listed samples
  xlabel: time
  ylabel: amplitude
  coordinates: (0,0.1) (1,0.8) (2,1.1) (3,0.7) (4,0.2)
  mark: square
  style: scientific
  legend: samples
  axis: box
  ticks x: 0, 1, 2, 3, 4
  ticks y: 0, 0.5, 1, 1.5
  annotate 2,1.1: peak

@plot #file Table coordinates
  xlabel: time
  ylabel: amplitude
  from #samples: Time -> Amplitude
  mark: circle
  style: scientific
  axis: box
  legend: Amplitude

@plot #expr Expression on table data
  xlabel: time
  ylabel: amplitude squared
  from #samples: Time -> Amplitude
  expression: y^2
  mark: circle
  axis: box
  legend: squared

@plot #pts Sidecar file rows
  file: pts.txt
  expression: 2*y
  xlabel: time
  ylabel: doubled amplitude
  legend: 2y
  mark: circle

@plot #ptsraw File amplitude only
  file: pts.txt
  xlabel: time
  ylabel: amplitude
  legend: pts file
  mark: circle

@plot #ptsExpr File with expression
  file: pts.txt
  expression: y^2
  xlabel: time
  ylabel: amplitude squared
  legend: y squared
  mark: circle

@plot #fileTable File table spec
  file: #samples: Time -> Amplitude
  mark: circle
  xlabel: time
  ylabel: amplitude
  legend: file table
  axis: box

## Dual ordinates, colours and named styles

[#dual] puts amplitude on the left axis and current on the right. [#crimson], [#navy] and [#green] paint different stroke colours. [#styles], [#marks] and [#dense] use named style sets. [#cycle] cycles marks, dashes and inks.

@plot #dual Voltage and current
  xlabel: time
  ylabel: amplitude
  y2label: current
  from #samples: Time -> Amplitude
  y2 from #samples: Time -> Current
  y2: 0..0.24
  ticks y2: 0, 0.06, 0.12, 0.18, 0.24
  legend: amplitude, current
  axis: box

@plot #crimson Crimson stroke
  color: crimson
  coordinates: (0,0.2) (1,0.8) (2,0.4) (3,0.9)
  legend: crimson

@plot #navy Navy stroke
  color: navy
  style: dashed
  coordinates: (0,0.9) (1,0.3) (2,0.7) (3,0.2)
  legend: navy

@plot #green Green stroke
  color: green
  coordinates: (0,0.3) (1,0.9) (2,0.6) (3,1.0)
  legend: green

@plot #styles Named report style
  style: report
  coordinates: (0,0.5) (1,1.2) (2,0.8) (3,1.1)
  coordinates: (0,1.0) (1,0.7) (2,1.3) (3,0.9)
  xlabel: x
  ylabel: y
  legend: primary, secondary

@plot #marks Named marks style
  style: marks
  coordinates: (0,0.4) (1,1.0) (2,0.7) (3,1.2)
  xlabel: x
  ylabel: y
  legend: marks

@plot #dense Named dense style
  style: dense
  scale: 1.15
  coordinates: (0,0.3) (1,0.9) (2,0.5) (3,1.1)
  xlabel: x
  ylabel: y
  legend: dense

@plot #cycle Cycle list
  cycle
  coordinates: (0,1) (1,2) (2,1.4) (3,2.2)
  coordinates: (0,2) (1,1.2) (2,2.1) (3,1.1)
  coordinates: (0,0.4) (1,0.8) (2,0.5) (3,0.9)
  legend: first, second, third

## Plot families

@plot #linear Explicit linear plot
  linear
  coordinates: (0,0.2) (1,0.9) (2,0.5) (3,1.1)
  xlabel: x
  ylabel: y
  legend: linear
  axis: box

@plot #smooth Smooth samples
  smooth
  coordinates: (0,0) (1,1) (2,0.2) (3,0.8)
  mark: circle
  xlabel: x
  ylabel: y
  legend: smooth

@plot #stairs Constant stairs
  const
  coordinates: (0,0.2) (1,0.8) (2,0.4) (3,0.9)
  xlabel: step
  ylabel: level
  legend: stairs

@plot #jump Jump discontinuity
  jump
  coordinates: (0,0.2) (1,0.8) (1,0.35) (2,1.0) (3,0.5)
  mark: circle
  xlabel: x
  ylabel: y
  legend: jump

@plot #hist Sample histogram
  hist
  coordinates: (0,1) (1,2) (2,2) (3,4) (4,3) (5,5) (6,2) (7,4)
  xlabel: value
  ylabel: count
  legend: bins
  axis: box

@plot #box Quartiles
  boxplot
  coordinates: (0,1) (1,2) (2,2) (3,4) (4,8)
  coordinates: (0,2) (1,3) (2,3) (3,5) (4,6)
  xlabel: sample
  ylabel: value
  legend: left, right

@plot #comb Comb stems
  comb
  coordinates: (0,1) (1,2) (2,1.4) (3,2.2)
  xlabel: x
  ylabel: y
  legend: count

@plot #quiver Local field
  quiver: 0 0 1 0.4; 1 0 1 -0.1; 2 0.5 1 0.2
  xlabel: x
  ylabel: y
  legend: field
  annotate 1,0.4: flow

@plot #stack Stacked series
  stacked
  coordinates: (0,1) (1,1.2) (2,0.8)
  coordinates: (0,0.6) (1,0.7) (2,0.9)
  xlabel: x
  ylabel: total
  legend: base, extra

@plot #area Area under the samples
  area
  treatment: hatch
  coordinates: (0,0.4) (1,1.1) (2,0.7) (3,1.3)
  xlabel: x
  ylabel: y
  legend: area

@plot #closed Closed filled path
  closed
  coordinates: (0,0) (1,1) (2,0.2) (1,-0.4)
  xlabel: x
  ylabel: y
  legend: region

@plot #mesh One-dimensional mesh
  mesh
  colormap
  colorbar
  coordinates: (0,0.2) (1,0.8) (2,0.4) (3,0.9)
  xlabel: x
  ylabel: value
  legend: mesh

@plot #gap Interrupted axis
  x: 0..6
  break: 2..3
  exp(-x)
  xlabel: time
  ylabel: decay
  legend: break

@plot #patch Triangular patch
  patch: (0,0) (1.4,1.1) (2.2,0.1)
  xlabel: x
  ylabel: y
  legend: patch

@plot #matrix Matrix map
  colormap
  matrix: 1 2 3; 2 4 1; 3 1 2
  colorbar
  xlabel: column
  ylabel: row
  legend: heat

@plot #polar Polar cardioid
  polar
  x: 0..6.28
  1+cos(x)
  xlabel: theta
  ylabel: radius
  legend: cardioid

@plot #tie Tied series
  tieline
  coordinates: (0,0.2) (1,0.8) (2,1.0)
  coordinates: (0,1.1) (1,0.5) (2,0.3)
  xlabel: time
  ylabel: level
  ticks x: 0, 1, 2
  axis: box
  legend: left, right

@plot #smith Impedance
  smith
  coordinates: (0.5,0.5) (1,1) (2,-0.5)
  xlabel: resistance
  ylabel: reactance
  legend: trace

@plot #surf Quadratic bowl
  3d
  x: -2..2
  y: -2..2
  z: 0..8
  ticks z: 0, 2, 4, 6, 8
  xlabel: x
  ylabel: y
  zlabel: z
  legend: bowl
  x^2+y^2

@plot #graphic External graphic source
  graphic: profile.png
  xlabel: sample
  ylabel: profile
  legend: profile

## Axes, scales and annotations

@plot #log Log response
  log xy
  x: 10..100
  y: 1..2
  log10(x)
  xlabel: frequency
  ylabel: gain
  axis: box
  ticks x: 10, 20, 50, 100
  legend: response

@plot #logY Log-scaled y
  log y
  x: 1..4
  coordinates: (1,1) (2,10) (3,100) (4,1000)
  xlabel: decade
  ylabel: magnitude
  axis: box
  legend: decades

@plot #exp Exponential decay
  x: 0..4
  exp(-x)
  xlabel: time
  ylabel: decay
  axis: box
  legend: exp

@plot #err Error bars and fit
  coordinates: (0,1) (1,2) (2,2.1) (3,3)
  error 1 2 0.2 0.1
  fit
  annotate 2,2.1: peak
  ticks x: 0, 1, 2, 3
  ticks y: 1, 2, 3
  xlabel: index
  ylabel: value
  legend: measured

@plot #clip Unclipped range
  clip: off
  coordinates: (0,0.2) (1,1.4) (2,0.6)
  xlabel: x
  ylabel: y
  legend: clip off

@plot #clipOn Clipped domain
  x: 0..2
  coordinates: (0,0.2) (1,0.8) (2,0.5) (3,1.2)
  xlabel: x
  ylabel: y
  legend: clip on
  axis: box

@plot #slice Domain exclusion
  x: 0..6.28
  sin(x)
  exclude: 3.14
  xlabel: x
  ylabel: sin(x)
  legend: segment

@plot #sym Symbolic categories
  coordinates: (Mon,1) (Tue,3) (Wed,2)
  symbolic x: Mon, Tue, Wed
  xlabel: day
  ylabel: load
  mark: circle
  axis: box
  legend: load

@plot #symY Symbolic y labels
  symbolic y: low, mid, high, peak
  coordinates: (0,low) (1,mid) (2,high) (3,peak)
  xlabel: stage
  ylabel: level
  mark: square
  axis: box
  legend: track

@plot #dots Dot treatment markers
  treatment: dot
  coordinates: (0,0.4) (1,1.0) (2,0.6) (3,0.9)
  xlabel: x
  ylabel: y
  legend: dots

@plot Pair Grouped panels
  group:
  x: 0..2
  exp(-x)
  xlabel: x
  ylabel: decay
  group:
  x: 0..2
  0.5*x^2
  xlabel: x
  ylabel: growth

@plot #sine Full sine curve
  x: 0..6.28
  sin(x)
  xlabel: x
  ylabel: sin(x)
  axis: box
  legend: sine

@histogram #chartHist Chart histogram
  xlabel: runtime
  ylabel: count
  legend: samples
  axis: box
  style: scientific
  ticks: 0, 1, 2, 3, 4, 5
  1
  2
  2
  3
  5
  4

@bars #bars Category bars
  xlabel: batch
  ylabel: ms
  style: scientific
  legend: runtime
  A: 1
  B: 3
  C: 2

@bars #chartCrimson Crimson chart bars
  color: crimson
  xlabel: batch
  ylabel: ms
  legend: crimson
  A: 2
  B: 4
  C: 3

@bars #chartNavy Navy chart bars
  color: navy
  xlabel: batch
  ylabel: ms
  legend: navy
  A: 3
  B: 2
  C: 4

@scatter #scatter Scatter marks
  xlabel: index
  ylabel: value
  legend: samples
  mark: circle
  ticks: 0, 1, 2
  0 0.1
  1 0.3
  2 0.3

@line #chartLine Chart line
  from #samples: Time -> Amplitude
  xlabel: time
  ylabel: amplitude
  legend: track
  style: report
  axis: box

@smooth #chartSmooth Smooth track
  from #samples: Time -> Amplitude
  fit
  xlabel: time
  ylabel: amplitude
  legend: smooth
  mark: circle
  axis: box

@line #chartCycle Cycled line series
  cycle
  from #samples: Time -> Amplitude, Current
  xlabel: time
  ylabel: value
  legend: amplitude, current
  axis: box

@line #chartGreen Green line stroke
  color: green
  from #samples: Time -> Amplitude
  xlabel: time
  ylabel: amplitude
  legend: green track
  axis: box

@stacked #chartStack Stacked samples
  from #samples: Time -> Amplitude, Current
  xlabel: time
  ylabel: value
  legend: amplitude, current

@quiver #chartQuiver Chart vectors
  xlabel: x
  ylabel: y
  legend: flow
  axis: box
  0 0 1 0.5
  1 1 0.6 -0.4
  2 0.5 0.5 0.3

@comb #chartComb Comb bars
  xlabel: slot
  ylabel: count
  legend: comb
  axis: box
  t0: 1
  t1: 2
  t2: 1.4

@bars #chartOutline Outlined chart bars
  treatment: outline
  xlabel: batch
  ylabel: ms
  legend: outline
  axis: box
  A: 2
  B: 3.5
  C: 2

@boxplot #chartBox Sample spreads
  from #samples: Time -> Amplitude, Current
  xlabel: series
  ylabel: value
  legend: amplitude, current
  axis: box

@line #chartFit Fitted track
  from #samples: Time -> Amplitude
  fit
  annotate peak near 2
  xlabel: time
  ylabel: amplitude
  legend: fit

@bars #chartErr Bars with error
  xlabel: batch
  ylabel: ms
  legend: runtime
  error B 3 0.4
  A: 1
  B: 3
  C: 2

@stairs #chartStairs Chart stairs
  from #samples: Time -> Amplitude
  xlabel: time
  ylabel: level
  legend: stairs
  axis: box

@area #chartArea Chart area
  treatment: hatch
  from #samples: Time -> Amplitude
  xlabel: time
  ylabel: amplitude
  legend: area

@bars #chartHatch Hatched chart bars
  treatment: hatch
  xlabel: batch
  ylabel: ms
  legend: hatch
  A: 2
  B: 4
  C: 2.5

@scatter #chartLog Log-y scatter
  scale: log-y
  xlabel: slot
  ylabel: magnitude
  legend: decades
  mark: circle
  0 1
  1 10
  2 100

@scatter #chartCompare Dual-series scatter
  from #samples: Time -> Amplitude, Current
  xlabel: time
  ylabel: value
  legend: amplitude, current
  mark: circle

@scatter #chartLogX Log-x scatter
  scale: log-x
  xlabel: decade
  ylabel: gain
  legend: log x
  mark: circle
  1 1
  10 2
  100 3

@scatter #chartLogLog Log-log scatter
  scale: log-log
  xlabel: frequency
  ylabel: response
  legend: decades
  mark: circle
  1 1
  10 10
  100 100
