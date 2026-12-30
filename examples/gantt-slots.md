@import gantt
@article
# Hourly Bench Work
@author Lab Notes

## Nested groups and extra links

The schedule in [#slots] uses hour slots, ISO and dotted dates, title rows and a today rule. Nested groups keep board and firmware work named. Start-to-start and finish-to-finish links sit beside the usual finish-to-start joins.

@gantt #slots Bench day
  start 2026-03-04
  unit hour
  titles hour
  vrules day
  style box
  labels progress
  today 2026-03-04T02:00
  vline 2026-03-04T01:00
  note 2026-03-04T01:00 Standup
  group Hardware
    group Board
      Layout: 3h progress 50
      Route: 2h ss after Layout
    end
    Bringup: 2h at 2026-03-04T04:00
    Check: 2h ff after Route
  end
  Freeze: milestone sf after Bringup
  Ship: milestone fs after Freeze

## Week and month canvases

Longer plans can count weeks or months. The week chart starts on 04.03.2026, Kickoff uses 2026/03/04, and the hour chart uses 2026-03-04.

@gantt #weeks Fabrication window
  start 04.03.2026
  unit week
  titles month week
  Kickoff: milestone at 2026/03/04
  Fab: 3w progress 20
  Ship: milestone after Fab

@gantt #months Quarter plan
  start 2026-01-01
  unit month
  titles year month
  Design: 2m progress 40 label Draft
  Build: 3m after Design
  Review: milestone after Build

@gantt #slash Slash date
  start 2026/03/04
  unit week
  titles month week
  Kickoff: milestone at 2026/03/04
  Probe: 2w

@gantt #days Day canvas
  start 2026-03-04
  unit day
  titles month day
  Probe: 2d progress 25
  Report: 2d after Probe

@gantt #bars Bar labels
  start 2026-03-04
  unit day
  titles month day
  labels bar
  Draft: 2d
  Edit: 2d after Draft

@gantt #inside Inside labels
  start 2026-03-04
  unit day
  titles month day
  labels inside
  Draft: 3d
  Edit: 2d after Draft

@gantt #outline Outline bars
  start 2026-03-04
  unit day
  titles month day
  style outline
  Draft: 2d
  Edit: 2d after Draft

@gantt #fill Filled bars
  start 2026-03-04
  unit day
  titles month day
  style fill
  Draft: 2d
  Edit: 2d after Draft

@gantt #norules Hidden vertical rules
  start 2026-03-04
  unit day
  titles month day
  vrules off
  Draft: 2d
  Edit: 2d after Draft

@gantt #weekrules Week rules
  start 2026-03-04
  unit day
  titles month day
  vrules week
  Draft: 7d
  Edit: 7d after Draft

@gantt #monthrules Month rules
  start 2026-03-04
  unit day
  titles month
  vrules month
  Draft: 20d
  Edit: 20d after Draft

@gantt #hgrid Horizontal rules
  start 2026-03-04
  unit day
  titles month day
  hgrid on
  Draft: 2d
  Edit: 2d after Draft

@gantt #inline Inline labels
  start 2026-03-04
  unit day
  titles month day
  labels inline
  Draft: 2d
  Edit: 2d after Draft

