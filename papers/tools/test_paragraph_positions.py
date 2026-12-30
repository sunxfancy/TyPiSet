import unittest

from paragraph_positions import agrees, locate, paragraphs


class PositionTests(unittest.TestCase):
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
