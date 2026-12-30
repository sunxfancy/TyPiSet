@article
@page 700 900 48 1 12
@set lemma counter=lemma
@set lemma scope=section
# Theorem Styles and Proofs
@author Coverage Notes

This page shows theorem-like environments with shared and independent counters, custom heading names, starred unnumbered forms, plain and definition and remark styles with visible style declarations, a custom theorem style, and proof endings with optional headings and end-mark placement.

## Theorem-like environments
Theorems, definitions and remarks share the document. A starred theorem has a custom name and no number.

@theorem #plain Nonnegative squares
  For each real number $t$, we have $t^2 \ge 0$.

@theoremstar [Euler]
  The empty product equals one.

@definition #unit Unit interval
  The unit interval is the set of real numbers from 0 to 1.

@remark
  Definitions use upright text.

## Custom heading text
The printed heading can follow a declared name rather than the command name.

@theoremname theorem Claim
@theorem #claim Named heading
  The heading prints Claim rather than Theorem.

@theoremname theorem Theorem

## Counters
Lemmas use an independent counter. Theorems keep the shared theorem counter. Numbering within a section uses the section number.

## Results

@lemma #ind Independent lemma
  This lemma uses its own counter.

@lemma #ind2 Second lemma
  The lemma counter advances independently of theorems.

@theorem #shared Shared theorem
  This theorem continues the shared theorem counter.

@corollary #flow Flow preservation
  A corollary shares the theorem counter.

@theoremname corollary Note
@corollary #note Typed note
  The heading reads Note instead of Corollary.

@theoremname corollary Corollary

@proposition #prop Finite speed
  A proposition shares the theorem counter with theorems and corollaries.

@theoremname proposition Claim
@proposition #namedprop Typed claim
  The heading reads Claim instead of Proposition.

@theoremname proposition Proposition

@assumption #bound Bounded sequence
  The input sequence stays bounded on the interval.

@definitionstar [Notation]
  Starred definitions have no number.

@corollarystar [Immediate]
  A starred corollary has no number.

@example #trial Trial step
  A numbered example uses the example counter.

@remarkstar [Hint]
  A starred remark has no number.

@lemmastar [Auxiliary]
  A starred lemma has no number.

@propositionstar [Heuristic]
  A starred proposition has no number.

@theoremname lemma Lemma
@lemma #named Named lemma
  A declared name prints Lemma instead of the default label.

@theoremname lemma Lemma

## Styles
Plain style uses an emphasised body. Definition style uses upright text. Remark style uses an italic heading and upright body. Switching styles prints a declaration line on the page.

@theoremstyle plain
@theorem Plain claim
  Italic body text marks the plain style.

@theoremstyle definition
@definition #hole [Pigeonhole principle]
  Upright body text marks the definition style.

@theoremstyle remark
@remark [Aside]
  The remark heading is italic and the body is upright.

@theoremstyle note body=emphasis head=emphasis punct=.
@example Custom note
  A custom style sets an emphasised body and an emphasised heading.

@theoremstyle plain

## Proofs
A proof can keep the default heading or replace it. The end mark can sit on the last line, after a display, or be omitted.

@proof
  The default heading is Proof, and the end mark follows the last sentence.

@proof [Sketch]
  qed: here
  A note in brackets replaces the default Proof heading.

@theoremname proof Argument
@proof
  A declared name prints Argument instead of Proof.

@theoremname proof Proof

@proof !Proof of the Main Theorem
  qed: here
  The custom heading replaces Proof, and the end mark sits on this line.

@proof Display ending
  qed: display
  The last step is a displayed identity.
  $$
  a^2 + b^2 - 2ab = (a-b)^2
  $$

@proof Silent ending
  qed: none
  This proof omits the end mark.
