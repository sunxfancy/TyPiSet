"""Small geometry fixtures exercise both positive and negative detections."""
import unittest

from layout_quality import semantic_break
from visual_quality import baseline_changes, formula_gaps, rivers


class VisualTests(unittest.TestCase):
    def test_baseline(self):
        sample = dict(word_gaps=29000, variance_em2=.004, rivers=0, displays=590,
                      above_em=.88, below_em=.95, tight=0)
        def compare():
            return baseline_changes("29785", "595x842", sample)["regressions"]

        self.assertEqual(compare(), [])
        sample.update(word_gaps=100, variance_em2=.006, above_em=None, rivers=3, tight=1)
        self.assertCountEqual(compare(), ["word_gaps", "variance_em2", "above_em", "rivers", "tight"])

    def test_number_and_display_intro_need_a_successor(self):
        for text in ["60.", "67.", "97.", "118.", "172."]:
            self.assertEqual(semantic_break(["body", text]), "stranded_section")
        for text in ["For", "where", "or", "and"]:
            self.assertEqual(semantic_break([text]), "orphan_math_intro")
        self.assertIsNone(semantic_break(["60.", "So much for functions"]))
        self.assertIsNone(semantic_break(["the final paragraph in section 60."]))

    def test_river(self):
        rows = [(y, [(20, 24)]) for y in range(0, 65, 13)]
        self.assertEqual(list(rivers(rows, 10)), [[20, 24, 0, 39]])
        rows[2] = (26, [(23, 27)])
        self.assertEqual(list(rivers(rows, 10)), [])

    def test_paragraph_gap(self):
        rows = [(y, [(20, 24)]) for y in (0, 13, 40, 53)]
        self.assertEqual(list(rivers(rows, 10)), [])

    def test_formula(self):
        log = [('fill-text', (10, 10, 90, 19))]
        log.extend(('fill-path', (x, 20, x+5, 30)) for x in (40, 48, 55))
        log.append(('fill-text', (10, 40, 90, 50)))
        self.assertEqual(list(formula_gaps(log, 100, 10)), [(.1, 1, 20)])
        log.append(('fill-text', (84, 21, 94, 29)))
        self.assertEqual(list(formula_gaps(log, 100, 10, [(84, 20, 94, 30)])), [(.1, 1, 20)])
        log.pop()
        log.append(('fill-text', (10, 20, 30, 30)))
        self.assertEqual(list(formula_gaps(log, 100, 10)), [])


if __name__ == '__main__':
    unittest.main()
