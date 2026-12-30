"""Exercise the paper converter without requiring the local paper sources."""
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import pymupdf
    from PIL import Image
except ImportError:
    sys.exit(77)

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from papers.tools.convert_latex import (
    Figures, convert_body, convert_inline, expand_macros, sanitize_bib, take_optional,
)


assert convert_inline(r"\MakeLowercase{ABC $X^{Y}$}", {}) == r"abc $X^{Y}$"
macros = {"x": r"\longname", "longname": r"\frac{a}{b}"}
assert convert_inline(r"\textbf{Cost \$1 and $\x$}", macros) == r"<b>Cost \$1 and $\frac{a}{b}$</b>"
assert expand_macros(r"\xyz \\x", macros) == r"\xyz \\x"
try:
    expand_macros(r"\a", {"a": r"\b", "b": r"\a"})
except ValueError as exc:
    assert "Recursive" in str(exc)
else:
    raise AssertionError("macro cycle accepted")

matrix = r"\begin{pmatrix}a&b\\c&d\end{pmatrix}"
assert matrix in convert_body(r"\begin{equation}" + matrix + r"\end{equation}", {}, None)
assert convert_body(r"\begin{align*}x&=" + matrix + r"\end{align*}", {}, None).count(r"\nonumber") == 1

assert take_optional("[A [B]rest", 0) == ("A [B", 6)
assert take_optional("[{x[y]}]rest", 0) == ("{x[y]}", 8)
table = convert_body(r"""
\section{Results}\label{sec:test}
See \ref{sec:test} and \ref{tab:data}.
\begin{table*}
\caption{Data}\label{tab:data}
\begin{tabular*}{\linewidth}{p{2cm}cc}
\cline{2-3} & \multicolumn{2}{c}{Values} \\
\begin{tabular}[c]{@{}c@{}}test\\ set\end{tabular} & 2 & 3 \\
\multicolumn{3}{c}{Total} \\
\end{tabular*}
\end{table*}
""", {}, None)
assert "## Results {#sec-test}" in table and "[#wide-tab-data]" in table
assert "|  | Values |  |" in table and "| Total | > | > |" in table

assert "| test set | 2 | 3 |" in table
assert convert_inline(r"$\num{5.9e-4}$", {}) == r"$5.9\times 10^{-4}$"
notes = convert_body(r"A\footnotemark B\footnote{two} C\footnotetext{one}", {}, None)
assert "A[^fn1] B[^fn2]" in notes and "[^fn1]: one\n[^fn2]: two" in notes

body = convert_body(r"""
See \eqref{eq:first}, \eqref {eq:last} and \eqref{eq:display}.
\begin{align}
&a = \x \label{eq:first}\\[3pt]
b &= 2 \notag \\
c &= 3 \label{eq:last}
\end{align}
Before \[d=4\label{eq:display}\] after \emph{math}.
""", macros, None)
assert r"\frac{a}{b}" in body and "<i>math</i>" in body
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    figures = Figures(root, root / "figures")
    saved = figures.save(Image.new("RGB", (2000, 1800)), "grid.png")
    with Image.open(root / saved) as image:
        assert image.width * image.height * 3 <= 8 * 1024 * 1024

    bib = root / "input.bib"
    bib.write_text("@misc{a, year={n.d.}}", encoding="utf8")
    sanitize_bib(bib, root / "clean.bib")
    assert (root / "clean.bib").read_text(encoding="utf8") == bib.read_text(encoding="utf8")

    source, book, pdf = root / "paper.md", root / "paper.typs", root / "paper.pdf"
    source.write_text("@import tables\n@article\n# Tables\n\n" + table, encoding="utf8")
    subprocess.run([sys.argv[1], "build", source, book], check=True)
    source.write_text("@import align\n@article\n# Test\n\n" + body, encoding="utf8")
    subprocess.run([sys.argv[1], "build", source, book], check=True)
    subprocess.run([sys.argv[1], "export", book, pdf, "--target", "595x842", "--format", "pdf"], check=True)
    with pymupdf.open(pdf) as doc:
        links = [link for page in doc for link in page.get_links()]
        assert len(links) == 3 and len({link["to"].y for link in links}) == 3, links
