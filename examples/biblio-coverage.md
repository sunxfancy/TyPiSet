@article
@cite-style author-year
@page 700 900 50 1 12

# Citing Sources Completely
@author Methods Notes
@locale en
@bibstyle authoryear
@cite-options full-first
@cite-alias knuth1984 LP
@backref
@pagenumbering roman

## Links and names {#links}
See the [project notes](https://example.org/notes), \url{https://example.org/guide}, and \href{https://example.org/manual}{manual page}.
Jump to [the notes heading](#links) and return to [#links name] on [#links page].
The outline, notes, and forms targets use @bookmark entries with named {#outline}, {#notes}, and {#forms} ids.
[@pair1999] opens with the full author list on first use. Later the narrative cites [+@pair1999] in shortened form.
The first parenthetical name is [@hopper1952 full].
The historical account [+@hopper1952] keeps the full author name on the first narrative citation.
A parenthetical alias follows [@knuth1984 alias]. Knuth (1984) is also available as [!@berg1999].
See [cf. @knuth1984 | p. 12] and compare [@knuth1997*].
Prenote only [cf. @hopper1952] and note [see @knuth1984 | reprint].
Forced bare cite [!@knuth1984] after a stop.
Author-only [@knuth1984 author] and year-only [@knuth1984 year] citations round out the natbib command family.
Grouped keys print as [@knuth1984; @knuth1997], with a prenote as [cf. @hopper1952; @knuth1984].
Grouped locators print as [@knuth1984, p. 12; @hopper1952].
The volume set cites [@knuthvol; @reprintfa; @knuthsupp].
The laboratory report is cited locally as [@^labreport].

@bookmark 1 Coverage outline {#outline}
@bookmark 2 Additional notes {#notes}
@bookmark 3 Form appendix {#forms}

## Claims {#claims}
@crefname Theorem Claim
@crefabbr Theorem Thm.
@theorem #one First claim
  Body of the first claim.
@theorem #two Second claim
  Body of the second claim.
@theorem #three Third claim
  Body of the third claim.
[##one] opens the paragraph in sentence case. Mid-sentence [#one] stays lowercase.
The text also uses [#one abbr], [#one:#three], [#one, #two, #three], and [#one name].
The first claim is on [#one page].
Jump to the \href{#claims}{claims section} or read [#claims name].

## Forms
@textfield email Address
@checkbox agree Subscribe
@choice color Red / Green / Blue
@button send Submit

## Types
[@datedvol] shows data annotation, the Spring 2011 season label, and related-update lines in the bibliography.
[@aprilday] prints April 3, 2011 (2011-04-03) in the bibliography.
The set entry [@coreset] nests Core readings with its member articles in the bibliography.
Each catalogue type is cited so the bibliography prints identifying fields:
[@knuthmv; @knuthvol; @reprintfa; @knuthsupp; @workshopbk; @essays; @essaymv; @essayone; @essayextra; @signals; @texbookman; @oddnote; @typohelp; @clockpat; @quarterly; @qinsert; @acmproc; @acmseries; @handbook; @handseries; @handentry; @labreport; @coreset; @sampler; @clockthesis; @draftnote; @datedvol; @aprilday; @hopper1952; @knuth1997].

@bibset notes labreport
@printbibliography notes

## Sorting and locale {#sorting}
The main References section keeps citation order. The author-ordered list below repeats the same keys sorted by family name.

@bibset authororder berg1999 clockpat clockthesis draftnote essaymv hopper1952 knuth1984 knuth1997 knuthmv knuthvol labreport pair1999 sampler signals texbookman
@printbibliography authororder

@locale fr
Chaînes biblatex en français pour manuel, thèse et logiciel : [@texbookman; @clockthesis; @sampler; @typohelp].

@bibset frbib texbookman clockthesis sampler typohelp
@printbibliography frbib

@locale de
Deutsche Biblatex-Bezeichnungen für Software, Bericht und Datum: [@sampler; @labreport; @aprilday].

@bibset debib sampler labreport aprilday
@printbibliography debib

@locale es
Cadenas biblatex en español para software e informe : [@sampler; @labreport].

@bibset esbib sampler labreport
@printbibliography esbib

@locale en

## Later decimal page {#later}
@pagenumbering decimal
This page uses a decimal label after the roman front matter. Return to [#links page].
