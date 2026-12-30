@article
@page 595 842 50 1 12

# Searching a List
@author Algorithms Notes

## Standalone routines
A procedure and a function can stand outside an algorithm float.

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

@keywordset english

@algorithmstyle ruled

@algorithm #walk Walk the list
  keywords: on
  in: items
  for item in items
    if item > 0
      keep(item)
    else
      drop(item)
    endif
  endfor

@listofalgorithms
