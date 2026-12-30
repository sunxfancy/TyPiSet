@import tables
@article
# Grouped Error Measurements
@author Evaluation Notes

## Error model

The reference value is fixed for each pair of observations in [#errors]. The residual is measured in milliseconds.

$$r=x-y\label{residual}$$

@table #errors Paired residuals
  widths: *,*,auto,auto
  groups: Setting | > | Observation | >
  Model | Metric | Run | Error
  Baseline | > | A1 | 0.12
  ^ | ^ | A2 | 0.08
  ---
  Adjusted | > | A3 | 0.04
  ^ | ^ | A4 | 0.03
  ---
  Residual \eqref{residual} | > | B1 | 0.21
  ---
  ^ | ^ | B2 | 0.14
  ---
  Offset $x-y$ | > | C1 | 0.09
  ^ | ^ | C2 | 0.06
