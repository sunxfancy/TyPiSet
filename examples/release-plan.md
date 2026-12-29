@import gantt
@article
# Scheduling a Revision
@author Research Notes

## Parallel review

In [#revision], analysis takes two days and the independent data audit takes one. Both start on December 30. The diamond marks the earliest day the team can freeze the results.

@gantt #revision New Year revision
  start 2025-12-30
  Analysis: 2d
  Audit: 1d at 2025-12-30
  Freeze: milestone after Analysis, Audit
  Writing: 2d after Freeze
  Submit: milestone after Writing

## Relative dates

Without a calendar date, the schedule starts on day one. The kickoff and the first edit can share a date.

@gantt #proofs Final proofs
  Kickoff: milestone
  Edit: 3d after Kickoff
  Check: 2d after Edit
  Release: milestone after Check
