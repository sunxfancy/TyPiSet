@article
@cite-style author-year
@page 700 900 50 1 12

# Références croisées
@author Methods Notes
@locale fr
@bibstyle authoryear

## Chaînes biblatex
Manuel, thèse et logiciel : [@texbookman; @clockthesis; @sampler].

@bibset frbib texbookman clockthesis sampler
@printbibliography frbib

## Preuves {#preuves}
@theorem #borne Bound
  Le résultat tient.
Voir [#borne] et la forme abrégée [#borne abbr].
[##borne] commence la phrase. La page est [#borne page]. Nommé [#borne name].
