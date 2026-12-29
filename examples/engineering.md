@import circuit
@import sequence
@import gantt
@import plot
@article
@page 595 842 50 1 12
@page 280 540 20 1 11

# A Sensor Sampling Pipeline
@author Engineering Notes    /    03
@abstract We trace an input signal from a passive low-pass filter to a digital acquisition service. The traces and schedule are illustrative.

## Signal conditioning
In [#filter] the capacitor shunts high-frequency components to ground. The output is measured across the capacitor.

@circuit #filter RC input stage
  Vin -- R1 10k -- Vout
  Vout -- C1 100nF -- GND

The horizontal axis in [#gain] is frequency normalized by the cutoff frequency. At the cutoff the gain is approximately 0.707.

@plot #gain Magnitude response
  x: 0..4
  y: 0..1
  1/sqrt(1+x^2)

## Acquisition
The sampler waits for a conversion before returning a reading.

@sequence #read Read request
  Client -> Sampler: read
  Sampler -> ADC: convert
  ADC --> Sampler: sample
  Sampler --> Client: result

@timing #bits One conversion
  CLK:   0101 0101 0101
  START: 0110 0000 0000
  BUSY:  0011 1111 0000
  READY: 0000 0000 0110

## Integration
@gantt #plan Delivery plan
  start 2026-05-04
  Design: 2d
  Board: 5d
  Firmware: 4d after Design
  Test: 3d after Board, Firmware
  Review: 2d

Firmware and board work run in parallel. Testing starts when both tasks finish.

## Verification
For the input stage in [#filter], one time constant is 1 ms. We use the ideal step response as a baseline. The solid trace shows charging and the dashed trace shows discharge. Time is measured in milliseconds.

@plot #response Normalized step response
  x: 0..5
  y: 0..1
  1 - exp(-x)
  exp(-x)

After five time constants, the remaining error is below one percent of the initial step.
