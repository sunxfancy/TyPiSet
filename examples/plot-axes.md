@import tables
@import plot
@article
# Sampling a Driven Oscillator
@author Numerical Notes

## Coordinate lists and table files

[#trace] draws listed coordinates, then a second series from the table. `file: #samples: Time -> Amplitude` reads the same table. A bare path such as `file: pts.txt` is rejected because the parser cannot open files. The dashed fit is a straight regression line. Error bars and an annotation mark the peak.

@table #samples Oscillator samples
  Time | Amplitude
  0 | 0.1
  1 | 0.8
  2 | 1.1
  3 | 0.7
  4 | 0.2

@plot #trace Amplitude versus time
  xlabel: time
  ylabel: amplitude
  coordinates: (0,0.1) (1,0.8) (2,1.1) (3,0.7) (4,0.2)
  from #samples: Time -> Amplitude
  file: #samples: Time -> Amplitude
  mark: square
  treatment: outline
  style: dashed
  fit
  error 2 1.1 0.1
  annotate 2,1.1: peak
  ticks x: 0, 1, 2, 3, 4
  ticks y: 0, 0.5, 1, 1.5
  axis: box

## Polar, Smith and a 2D surface

[#polar] uses polar axes. [#smith] draws resistance circles and reactance arcs, then plots impedance samples as (resistance, reactance). [#surf] draws z = x^2 + y^2 as an isometric mesh.

@plot #polar Cardioid sketch
  polar
  x: 0..6.28
  1+cos(x)

@plot #smith Impedance samples
  smith
  coordinates: (0.5,0.5) (1,1) (2,-0.5)

@plot #surf Quadratic bowl
  3d
  x: -2..2
  y: -2..2
  xlabel: x
  ylabel: y
  zlabel: z
  x^2+y^2

## Interrupted and logarithmic axes

@plot #logresp Log response
  log xy
  x: 10..100
  y: 1..4
  log10(x)

@plot #gap Interrupted decay
  x: 0..6
  break: 2..3
  exp(-x)
