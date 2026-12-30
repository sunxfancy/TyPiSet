@import gantt
@article
# Hourly Bench Work
@author Lab Notes

## Nested groups and extra links

The schedule in [#slots] uses hour slots, ISO and dotted dates, title rows and a today rule. Nested groups keep board and firmware work named. Start-to-start and finish-to-finish links sit beside the usual finish-to-start joins.

@gantt #slots Bench day
  start 2026-03-04
  unit hour
  titles day hour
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

Longer plans can count weeks or months. Slash and day-month dates stay on the same calendar.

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
