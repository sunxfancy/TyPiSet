import unittest

import tempfile
from pathlib import Path

import pymupdf
from paragraph_positions import agrees, index, line_indexes, locate, paragraphs, repeated_start


class PositionTests(unittest.TestCase):
    def test_list_references_disambiguate_repeated_starts(self):
        source = r"""\begin{enumerate}[(a)]
\item\label{one} Left branch.
\item\label{two} Right branch.
\end{enumerate}
For case \ref{two}, the rule."""
        text = list(paragraphs(source))[-1]
        self.assertEqual(text, "For case (b), the rule.")
        lookup = {"forc": [("forcaseatherule", 1), ("forcasebtherule", 2)]}
        self.assertEqual(locate(lookup, text), 2)

    def test_bare_roman_reference_is_not_body_prose(self):
        source = r"""\ref{second}

\begin{enumerate}[\upshape (i)]
\item First.
\item\label{second} Second.
\end{enumerate}"""
        self.assertEqual(list(paragraphs(source)), ["First.", "Second."])

    def test_item_title_before_display_beats_similar_prose(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "list.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                page.insert_text((72, 80), "Probability measures and distances.")
                page.insert_text((90, 200), "(c) Probability measures and:")
                page.insert_text((140, 220), "ABCD xyz")
                page.insert_text((72, 240), "where the following conditions hold.")
                doc.save(path)
            pos = locate(index(path), "Probability measures and : where")
            self.assertEqual(pos[2:], (90, 200))

    def test_split_bullet_fragments_retain_the_marker_baseline(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "fractions.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                # WinAnsi 0x95 is a bullet in Helvetica.
                page.insert_text((80, 100), "\x95", fontsize=10)
                page.insert_text((92, 96), "x", fontsize=7)
                page.insert_text((92, 103), "y", fontsize=7)
                page.insert_text((125, 103), "Ratio of finite measures.")
                page.insert_text((95, 116), "Separate paragraph below.")
                page.insert_text((270, 150), "\x95")
                page.insert_text((340, 150), "Independent column text.")
                page.insert_text((80, 200), "\x95")
                doc.new_page().insert_text((120, 200), "Next page paragraph.")
                doc.save(path)
            full = index(path)
            self.assertEqual(locate(full, "Ratio of finite measures.")[2:], (80, 100))
            self.assertEqual(locate(full, "Separate paragraph below.")[2:], (95, 116))
            self.assertEqual(locate(full, "Independent column text.")[2:], (340, 150))
            self.assertEqual(locate(full, "Next page paragraph."), (2, False, 120, 200))

    def test_formula_definitions_require_unique_complete_text(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "symbols.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                page.insert_text((80, 70), "\x95 max(x): Upper bound of the sample.")
                page.insert_text((80, 100), "\x95 f(t): A continuous mapping.")
                page.insert_text((80, 130), "\x95 g(t): A continuous mapping.")
                doc.save(path)
            full = index(path)
            self.assertEqual(locate(full, ": Upper bound of the sample.")[2:], (80, 70))
            self.assertIsNone(locate(full, ": Upper bound of the"))
            self.assertIsNone(locate(full, ": A continuous mapping."))

    def test_alphabetic_marker_keeps_its_own_origin(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "items.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                page.insert_text((90, 100), "(iii) Ordered subsets occur here.")
                page.insert_text((96, 120), "(a) Another item follows.")
                doc.save(path)
            full, prose = line_indexes(path)
            self.assertIsNone(locate(full, "Ordered subsets occur here."))
            self.assertEqual(locate(prose, "Ordered subsets occur here.")[2:], (90, 100))
            self.assertEqual(locate(prose, "Another item follows.")[2:], (96, 120))

    def test_long_repeated_start_requires_exact_context(self):
        text = "Let the two distributions have finite second moments."
        key = "letthetwodistributionshavefinitesecondmoments"
        lookup = {"lett": [(key + "anentirelydifferentresult", 1),
                           (key + "theproofusesconvexity", 2)]}
        self.assertEqual(repeated_start(lookup, text, "The proof uses convexity."), 2)
        self.assertIsNone(repeated_start(lookup, text, "The proof uses continuity."))

    def test_repeated_start_requires_unique_context(self):
        text = "Refer to the details."
        following = "The following argument establishes uniqueness."
        entry = "refertothedetailsathefollowingargumentestablishesuniqueness"
        lookup = {"refe": [(entry, 1), ("refertothedetailsbanothersection", 2)]}
        self.assertEqual(repeated_start(lookup, text, following), 1)
        self.assertIsNone(repeated_start(lookup, text, "Too short."))
        lookup["refe"].append((entry, 3))
        self.assertIsNone(repeated_start(lookup, text, following))

    def test_command_definition_is_not_a_paragraph(self):
        source = r"""Before.

\newcommand{\aside}[2][black]{\textcolor{#1}{\emph{\# \textbf{#2}}}}
\setlength{\textfloatsep}{0pt}

After."""
        self.assertEqual(list(paragraphs(source)), ["Before.", "After."])

    def test_adjacent_math_preserves_intervening_paragraphs(self):
        source = r"""First $b$$_{k}$ sentence.

Middle paragraph with \$5.

$$x + y$$

Final $a$$b$ sentence."""
        self.assertEqual(list(paragraphs(source)), ["First sentence.", "Middle paragraph with 5.", "Final sentence."])

    def test_float_inside_paragraph(self):
        source = r"""Before.
\begin{figure}Image\end{figure}
After.

\setcounter{equation}{0}
\renewcommand{\theequation}{S\arabic{equation}}

Another
\begin{subequations}\begin{eqnarray}x&=&y\end{eqnarray}\end{subequations}
sentence."""
        self.assertEqual(list(paragraphs(source)), ["Before. After.", "Another sentence."])

    def test_abbreviated_reference(self):
        source = "Fig.~ shows all values from the previous experiment with new data."
        self.assertEqual(locate({"fig": [("figureshowsallvaluesfromthepreviousexperimentwithnewdata", 1)]}, source), 1)

    def test_body_boundaries(self):
        source = r"""\maketitle
\begin{abstract}Excluded\end{abstract}
\section{Start}
First
sentence
\begin{equation}x=y\end{equation}
continued.

Next paragraph.
\section*{References}
[1] Excluded.
\appendix
\section{More}
Additional prose."""
        self.assertEqual(list(paragraphs(source)), [
            'First sentence continued.', 'Next paragraph.', 'Additional prose.'])

    def test_standalone_title_cannot_supply_a_body_baseline(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "section.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                page.insert_text((40, 100), "2.1 Transport Models", fontname="hebo")
                page.insert_text((40, 130), "Transport models are evaluated in Figure 3.")
                doc.save(path)
            lookup = index(path, titles={"transportmodels"})
            self.assertEqual([pos[3] for _, pos in lookup["tran"]], [130])
            self.assertEqual(locate(lookup, "Transport models are evaluated in Figure 3.")[3], 130)

    def test_named_statement_body_origin(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "definition.pdf"
            title = "Definition 2 (Continuity)."
            x = 40 + pymupdf.get_text_length(title, fontname="hebo", fontsize=10)
            with pymupdf.open() as doc:
                page = doc.new_page()
                page.insert_text((40, 100), title, fontname="hebo", fontsize=10)
                page.insert_text((x, 100), " A map is continuous.", fontsize=10)
                doc.save(path)
            found = locate(index(path), "A map is continuous.")
            self.assertAlmostEqual(found[2], x + pymupdf.get_text_length(" ", fontsize=10), places=3)

    def test_numbered_run_in_heading(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "numbered.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                for title, body, y in [("2.1. Functions.", "We reserve notation.", 100),
                                       ("Open Problem 1.", "Does this hold?", 120)]:
                    page.insert_text((40, y), title, fontname="hebo")
                    x = 40 + pymupdf.get_text_length(title, fontname="hebo")
                    page.insert_text((x, y), " " + body)
                doc.save(path)
            self.assertIsNone(locate(index(path), "We reserve notation."))
            lookup = index(path, titles={"functions"})
            self.assertEqual(locate(lookup, "We reserve notation.")[3], 100)
            self.assertEqual(locate(lookup, "Does this hold?")[3], 120)

    def test_run_in_heading(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "heading.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                page.insert_text((40, 100), "Proof.", fontname="hebo", fontsize=10)
                x = 40 + pymupdf.get_text_length("Proof.", fontname="hebo", fontsize=10)
                page.insert_text((x, 100), "  The first sentence.", fontsize=10)
                doc.save(path)
            self.assertIsNone(locate(index(path), "The first sentence"))
            found = locate(index(path, {"proof"}), "The first sentence")
            self.assertAlmostEqual(found[2], x + pymupdf.get_text_length("  ", fontsize=10), places=3)
            self.assertEqual(found[3], 100)

    def test_math_font_fallback_preserves_formula_origin(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "prefix.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                page.insert_text((40, 100), "xy", fontname="cour")
                page.insert_text((53.2, 100), " The next sentence.")
                font = next(f for f in page.get_fonts() if f[3] == "Courier")
                doc.xref_set_key(font[0], "BaseFont", "/CMMI10")
                doc.save(path)
            full, prose = line_indexes(path)
            self.assertIsNone(locate(full, "The next sentence."))
            self.assertEqual(locate(prose, "The next sentence.")[2:], (40, 100))

    def test_invisible_formula_source(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "formula.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                formula = r"\mathcal{X}"
                page.insert_text((40, 100), formula, render_mode=3)
                x = 40 + pymupdf.get_text_length(formula)
                page.insert_text((x, 100), " denotes the underlying space.")
                doc.save(path)
            self.assertEqual(locate(index(path), "denotes the underlying space"),
                             (1, False, 40, 100))

    def test_numbered_statement(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "statement.pdf"
            with pymupdf.open() as doc:
                page = doc.new_page()
                page.insert_text((40, 100), "Lemma 2.", fontname="hebo")
                x = 40 + pymupdf.get_text_length("Lemma 2.", fontname="hebo")
                page.insert_text((x, 100), " A collection of sets.")
                doc.save(path)
            found = locate(index(path), "A collection of sets.")
            self.assertAlmostEqual(found[2], x + pymupdf.get_text_length(" "), places=3)

    def test_extended_prefix(self):
        common = "conditions" * 7
        one = common + "firstconclusion"
        two = common + "secondalternative"
        lookup = {"cond": [(one, 1), (two, 2)]}
        self.assertEqual(locate(lookup, one), 1)
        self.assertIsNone(locate(lookup, common))

    def test_tolerance(self):
        a = (1, False, 100, 100)
        self.assertTrue(agrees(a, (1, False, 112, 88)))
        for b in [None, (2, False, 100, 100), (1, True, 100, 100),
                  (1, False, 112.01, 100), (1, False, 100, 87.99)]:
            self.assertFalse(agrees(a, b))

    def test_ambiguity(self):
        lookup = {'this': [('thisparagraph', 1), ('thisparagraph', 2)]}
        self.assertIsNone(locate(lookup, 'This paragraph.'))
        lookup['this'].pop()
        lookup['this'].append(('thisheadingthisparagraph', 3))
        self.assertEqual(locate(lookup, 'This paragraph.'), 1)


if __name__ == '__main__':
    unittest.main()
