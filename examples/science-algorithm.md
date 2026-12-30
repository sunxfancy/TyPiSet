@article
@page 700 900 48 1 12
# Algorithm Layouts and Keywords
@author Coverage Notes

This page shows procedures and functions, ruled boxed and plain algorithm floats, input and output lines, line labels and references, Remark comments, conditionals with elseif, switch and loop keywords, French and German keyword sets, custom keywords with math steps, and a list of algorithms.

## Standalone routines
A procedure and a function stand outside an algorithm float. Input and output lines, a caption, line numbers and a line label are present.

@keywordset english

@procedure scan(items)
  for item in items
    visit(item)
  endfor

@function first(items)
  if items is empty
    return none
  else
    return items[0]
  endif

## Comments, conditionals, switch and loops
Inline comments print on a Remark line under the step. Conditionals, switches, loops and end keywords are bold.

@algorithmstyle ruled

@algorithm #walk Walk the list
  input: items
  output: kept items
  #start for item in items
    if item > 0  // keep the item
      keep(item) /* retain positive samples */
    elseif item < 0
      flag(item)
    else
      drop(item)
    endif
  endfor
  switch kind
    case ready
      start()
    otherwise
      wait()
  endswitch
  while remaining
    step()
  endwhile
  foreach value in items
    visit(value)
  endfor
  repeat
    poll()
  until done

See [#start].
See line [#gate] in [#boxed].

## Ruled, boxed and plain layouts
Algorithm 1 uses a ruled layout with horizontal rules. A boxed layout draws a frame. A plain layout omits float rules.

@algorithmstyle boxed

@algorithm #boxed Boxed search
  layout: boxed
  input: graph
  output: path
  #gate if ready
    go
  endif

@algorithmstyle plain

@algorithm Plain search
  layout: plain
  while open
    advance
  endwhile

@algorithmstyle ruled

@algorithm Ruled refill
  layout: ruled
  input: batch
  output: filled
  for item in batch
    refill(item)
  endfor

## Languages and custom keywords
French keywords and a custom halt word are bold. Step text can include math.

@keywordset french

@algorithm Marche
  language: french
  keywords: on
  si pret
    aller
  sinon
    attendre
  finsi

@keywordset german

@algorithm Zaehlen
  language: german
  keywords: on
  fuer item in liste
    besuche(item)
  endefuer

@keywordset english
@keywordset custom halt, visit, return, set

@algorithm Custom words
  visit(item)
  halt
  set $x = 1$
  if $n > 0$
    return $n$
  endif

Algorithm 8 dispatches each item in a foreach loop.

@algorithm Nested dispatch
  foreach item in items
    switch kind
      case urgent
        send(item)
      otherwise
        queue(item)
    endswitch
  endfor

@algorithm #quiet Quiet scan
  keywords: off
  /* wait until ready */
  #step if ready
    go
  endif

See line [#step] in [#quiet].

The list of algorithms follows.

@listofalgorithms
