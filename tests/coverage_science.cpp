#include <cstdio>
#include <stdexcept>
#include <string>
#include <typiset/typiset.hpp>
#include <vector>

namespace {
int failures = 0;

void expect(bool ok, const std::string& message) {
    if (!ok) {
        ++failures;
        throw std::runtime_error(message);
    }
}

std::string joined(const typiset::Document& doc) {
    std::string text;
    for (const auto& block : doc.blocks) {
        text += block.text;
        text += '\n';
        for (const auto& formula : block.formulas) {
            text += formula.tex;
            text += '\n';
        }
    }
    return text;
}

bool rejects(const std::string& source) {
    try {
        typiset::compile(source);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

void check_contains(const std::string& source, const std::string& needle) {
    const auto text = joined(typiset::compile(source));
    expect(text.find(needle) != std::string::npos, "missing " + needle + " in " + source);
}
} // namespace

int main() {
    try {
        check_contains("@import align\n@gather Pair\n  E = m c^2\n  p = m v", "E = m c^2");
        check_contains("@import align\n@alignat Grid\n  x &= 1 & y &= 2\n  xx &= 3 & yy &= 4",
                       "alignedat");
        check_contains("@import align\n@alignat Grid\n  x &= 1 & y &= 2", "\\qquad");
        check_contains("@import align\n@gather Named\n  a = b \\tag{Sum}", "Sum");
        check_contains("@import align\n@align Row\n  v &= 1 \\tag{M}", "M");
        check_contains("@import align\n@tags left\n@gather Named\n  a = b", "\\mathrm{(1)}");
        check_contains("@import align\n@subequations Split\n  u = 1\n  v = 2", "1a");
        check_contains("@import align\n@matrix pmatrix\n  a & b\n  c & d", "pmatrix");
        check_contains("@import align\n@cases\n  x & x > 0\n  -x & x < 0", "cases");
        check_contains("@import align\n@operatorname rank A", "\\operatorname{rank}");
        check_contains("@import align\n@mathtext therefore", "\\text{therefore}");
        check_contains("@import align\n@diagram\n  A -> B\n  v . v\n  C -> D", "\\rightarrow");
        check_contains("@import align\n@multline Long\n  a + b\n  + c = d", "multline");
        expect(rejects("@import align\n@align\n  a & = & b"), "align still rejects two axes");

        check_contains("@theoremstar [Euler]\n  One.", "Theorem");
        check_contains("@theorem #t [Smith]\n  Claim.", "(Smith)");
        check_contains("@set lemma counter=lemma\n## One\n@lemma\n  L", "Lemma 1.1");
        check_contains("@theoremstyle definition\n@definition\n  Upright.", "Definition");
        check_contains("@theoremstyle note body=emphasis\n@example\n  Custom.", "Example");
        check_contains("@proof\n  qed: none\n  Done.", "Done.");
        check_contains("@proof\n  qed: display\n  Done.", "\\square");

        check_contains("@procedure scan(items)\n  visit(item)", "Procedure");
        check_contains("@function first(items)\n  return items", "Function");
        check_contains("@keywordset english\n@algorithm Walk\n  if ready\n    go\n  endif", "if");
        check_contains("@algorithm Walk\n  if ready  // keep the item\n    go\n  endif",
                       "Remark. keep the item");
        check_contains("@theoremstyle note body=emphasis head=emphasis\n@example\n  Custom.",
                       "Custom theorem style note");
        check_contains("@algorithmstyle ruled\n@algorithm Box\n  step", "Box");
        check_contains("@algorithm One\n  step\n@listofalgorithms", "Algorithm 1");
        check_contains("@keywordset custom visit\n@algorithm Walk\n  visit(item)", "visit");
        check_contains("@keywordset french\n@algorithm Marche\n  si pret\n    aller\n  finsi",
                       "si");
        check_contains("@algorithm Math\n  keywords: on\n  set $x=1$", "x=1");

        check_contains("@import units\n@measure\n  1.2, 1.4 and 1.5 V", "1.4");
        check_contains("@import units\n@angle 12.5", "circ");
        check_contains("@import units\n@unit kohm", "ohm");
        check_contains("@import units\n@declareunit thou = mm\n@unit thou", "mathrm");
        check_contains("@import units\n@measure\n  1.25 +0.02 -0.01 V", "(1.25^{+0.02}_{-0.01})");
        check_contains("@import align\n@operatorname lim = Lim limits\n  _{n \\to \\infty}",
                       "\\mathrm{Lim}");
        check_contains("@import chemistry\n@ce H\\bond{1}C\\bond{2}C", "\\text{-}");
        check_contains("@import units\n@duration 2 h 30 min", "\\mathrm{min}");
        check_contains("@proposition\n  A claim.", "Proposition");
        check_contains("@assumption\n  Bounded.", "Assumption");
        check_contains("@definitionstar [Note]\n  Text.", "Notation");
        check_contains("@import units\n@unit angstrom", "\\AA");
        check_contains("@import units\n@qty 0.5(1) nm", "0.5");
        check_contains("@import chemistry\n@ce e-", "mathrm{e}");
        check_contains("@import align\n@operatorname det A", "\\det");
        check_contains("@algorithm #boxed Search\n  #gate if ready\n    go\n  endif\n\nSee line "
                       "[#gate] in [#boxed].",
                       "line 1");
        check_contains("@import units\n@qty 12.5 %", "\\%");
        check_contains("@import units\n@unit nm", "mathrm");
        check_contains("@corollarystar [Note]\n  Fast.", "Corollary");
        check_contains(R"($$\boxed{x}$$)", "\\boxed");
        check_contains("@import chemistry\n@ce O=O", "=");
        check_contains("@import units\n@qty 100 pm", "mathrm");
        check_contains("@import units\n@qty 2.5 angstrom", "\\AA");
        check_contains("@import chemistry\n@ce C#N", "#");
        check_contains("@example #x\n  Step.", "Example");
        check_contains("@remarkstar [Note]\n  Hint.", "Remark");
        check_contains("@import align\n$$\n\\binom{n}{k}\n$$", "binom");
        check_contains("@import align\n$$\n\\sum_{i=1}^{n} i\n$$", "sum");
        check_contains("@import units\n@qty 3.3 MHz", "mathrm");
        check_contains("@import units\n@unit \\joule", "mathrm");
        check_contains("@import chemistry\n@ce H2O2", "mathrm{H}");
        check_contains("@import chemistry\n@ce ^{18}O", "18");
        check_contains("@lemmastar [Aux]\n  L.", "Lemma");
        check_contains("@propositionstar [H]\n  P.", "Proposition");
        check_contains("@import align\n$$\n\\int_0^1 x^2\\,dx\n$$", "int");
        check_contains("@import units\n@qty 1.0 eV", "mathrm");
        check_contains("@import units\n@qty 500 mL", "mathrm");
        check_contains("@import chemistry\n@ce NO3^-", "mathrm");
        check_contains("@proof [Sketch]\n  qed: here\n  Short.", "Sketch");
        check_contains("@import align\n$$\n\\lim_{x \\to 0}\n$$", "lim");
        check_contains("@import units\n@qty 10 uF", "mathrm");
        check_contains("@import units\n@unit \\farad", "mathrm");
        check_contains("@import chemistry\n@ce NH4^+", "+");
        check_contains("@theoremname lemma Result\n@lemma\n  L.", "Lemma");
        check_contains("@import units\n@num 2.5e-3", "e-3");
        check_contains("@import units\n@duration 45 s", "\\mathrm{s}");
        check_contains("@import align\n@operatorname Tr A", "Tr");
        check_contains("@import chemistry\n@ce Ca(OH)2", "Ca");
        check_contains("@algorithm Quiet\n  keywords: off\n  if x\n    y\n  endif", "if");
        check_contains("@import align\n@align Gap\n  x &= 1\n  \\intertext{therefore}\n  y &= 2",
                       "therefore");
        check_contains("@import align\n@align Row\n  a &= b \\tag*{star}", "star");
        check_contains("@import align\n@operatorname sup = sup nolimits\n  _{x}", "sup");
        check_contains("@import units\n@qty 1.0 Gy", "Gy");
        check_contains("@import units\n@qty 12.5 deg", "circ");
        check_contains("@import chemistry\n@reaction N2 + O2 <--> 2 NO", "longleftrightarrow");
        check_contains("@theoremname proposition Claim\n@proposition\n  P.", "Claim");
        check_contains("@theoremname corollary Note\n@corollary\n  C.", "Note");
        check_contains("@theoremname proof Argument\n@proof\n  Body.", "Argument.");
        check_contains("@import align\nSee \\eqref{v}.\n@align Move\n  #v x &= 1", "eqref");
        check_contains("@import align\n@mathfont Font\n  mathbb R", "mathbb");
        check_contains("@import units\n@unit \\gram", "mathrm");
        check_contains("@import units\n@qty 500 g", "500");
        check_contains("@import chemistry\n@reaction 2 Na + Cl2 ->[spark][heat] 2 NaCl",
                       "xrightarrow");
        check_contains("@import chemistry\n@ce ^{235}U", "235");
        check_contains("@import units\n@measure\n  4.2 V (rms)", "rms");
        check_contains("@import units\n@measure\n  3+4i ohm", "mathrm{i}");
        check_contains("@import units\n@sisetup locale=de\n@measure\n  12.5 V", "12,5");
        check_contains("@import units\n@sisetup output-decimal-marker=,\n@num 1.5", "1,5");
        check_contains("@import units\n@scol #meter Log\n  columns: l "
                       "S[round-mode=places,round-precision=1]\n  Step | Value\n  Low | 1.2",
                       "1.2");
        check_contains("@import units\n@scol #sig Log\n  columns: l "
                       "S[round-mode=figures,round-precision=2]\n  Row | 12345\n  A | 12345",
                       "1.2");
        check_contains("@import units\n@qty 10 x 30 m", "times");
        check_contains("@import units\n@scol #fmt\n  columns: l S[table-format=2.1]\n  Row | "
                       "Value\n  A | 12\n  B | 1.2",
                       "12.0");
        check_contains("@import align\n@gather\n  #t a = b \\tag{Sum}", "Sum");
        check_contains("@import align\nSee \\eqref{e}.\n@gather Pair\n  #e E = m c^2\n  p = m v",
                       "eqref");
        check_contains("@import chemistry\n@ce SO2", "mathrm");
        check_contains("@algorithm Quiet\n  /* note */\n  #s if x\n    y\n  endif", "Remark. note");
        check_contains("@algorithm Box\n  input: data\n  output: path\n  step", "Input");
        check_contains("@import chemistry\n@ce Mg(OH)2", "Mg");
        check_contains("@import chemistry\n@reaction CH4 + 2O2 -> CO2 + 2H2O", "CO2");
        check_contains("@import units\n@measure 12.340(15) V", "12.340");
        check_contains("@import units\n@num 1.2, 1.4 and 1.5 V", "1.5");
        check_contains("@import units\n@num 10 to 20 mA", "20");
        check_contains("@import units\n@unit kohm", "mathrm");
        check_contains("@import align\n@cases dcases\n  x & x > 0", "array");

        check_contains("@import chemistry\n@ce Fe^{III}", "III");
        check_contains("@import chemistry\n@ce Fe III", "mathrm{III}");
        check_contains("@theoremstyle definition\n@definition\n  Upright.",
                       "Theorem style definition");
        check_contains("@algorithm Walk\n  switch kind\n    case ready\n      go\n  endswitch",
                       "mathbf{case}");
        check_contains("@import units\n@sisetup retain-explicit-plus=true\n@num +1.5", "+1");
        check_contains("@import units\n@sisetup retain-zero-exponent=false\n@num 2e0", "2");
        check_contains("@import units\n@sisetup locale=fr\n@measure\n  12.5 V", "12,5");
        check_contains("@import units\n@sisetup locale=zh\n@measure\n  12.5 V", "12,5");
        check_contains("@import units\n@measure\n  12.340 \u00b1 0.015 V", "\\pm");
        check_contains("@set lemma counter=lemma\n## One\n@lemma #a\n  L\n@lemma #b\n  M",
                       "Lemma 1.2");
        check_contains("@corollary\n  A corollary.", "Corollary");
        check_contains("@import chemistry\n@ce 1/2 O2", "frac{1}{2}");
        check_contains("@import chemistry\n@ce [Cu(NH3)4]^2+", "[");
        check_contains("@import chemistry\n@ce NO^.", "bullet");
        check_contains("@import chemistry\n@ce C_nH_{2n}", "_{n}");
        check_contains("@import chemistry\n@ce \\alpha", "alpha");
        check_contains("@import chemistry\n@ce C=C", "=");
        check_contains("@import chemistry\n@reaction H2O <=> H+ + OH-", "rightleftharpoons");
        check_contains("@import chemistry\n@reaction Ag+ + Cl- -> AgCl v", "downarrow");
        check_contains("@import chemistry\n@reaction Zn + 2H+ -> Zn^2+ + H2 ^", "uparrow");
        check_contains("@import chemistry\n@reaction Fe^3+ + e^- -> Fe^2+", "Fe");
        expect(rejects("@import chemistry\n@reaction H2 + O2 -> H2O"), "balance check remains");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
    return failures ? 1 : 0;
}
