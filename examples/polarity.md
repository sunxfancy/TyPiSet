@import circuit
@article
# Reading Circuit Polarity
@author Electronics Notes

## Series diode

In [#series], the positive terminal of the source connects to IN. The cathode bar of D1 faces the load. The resistor and capacitor share the OUT node.

@circuit #series Positive supply
  IN -- D1 Si -- OUT
  IN -- V1 5V -- GND
  OUT -- R1 1k -- GND
  OUT -- C1 1nF -- GND

## Negative supply

Reversing both components puts the positive terminal at ground and the cathode at IN. The load connections stay unchanged.

@circuit #negative Reversed polarity
  IN -- reverse D1 Si -- OUT
  IN -- reverse V1 5V -- GND
  OUT -- R1 1k -- GND
  OUT -- C1 1nF -- GND
