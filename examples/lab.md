@import chemistry as chem
@import statistics
@import units
@article
@page 595 842 54 1 12
@page 280 540 22 1 11

# Calcium Carbonate in Water
@author Laboratory Notes    /    01
@abstract A worked example using five illustrative readings. All concentrations refer to calcium carbonate.

## Reaction
The formula in [#precip] conserves each element.

@chem.reaction #precip Precipitation
  CaCl2(aq) + Na2CO3(aq) -> CaCO3(s) + 2NaCl(aq)

## Observations
The readings below are expressed in milligrams per litre.

:::summary #series Concentration (mg/L)
18, 20, 19
21, 22
:::

## Reporting units
The mean in [#series] can also be expressed per cubic metre.

@convert #scale 20 mg/L -> g/m3

The numerical value stays the same because the mass and volume units change by the same factor.
