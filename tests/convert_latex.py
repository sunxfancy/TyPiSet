"""Exercise the paper converter without requiring the local paper sources."""
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import pymupdf
    import PIL
except ImportError:
    sys.exit(77)

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from papers.tools.convert_latex import convert_body, convert_inline, expand_macros, sanitize_bib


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

body = convert_body(r"""
See \eqref{eq:first}, \eqref {eq:last} and \eqref{eq:display}.
\begin{align}
a &= \x \label{eq:first}\\[3pt]
b &= 2 \notag \\
c &= 3 \label{eq:last}
\end{align}
Before \[d=4\label{eq:display}\] after \emph{math}.
""", macros, None)
assert r"\frac{a}{b}" in body and "<i>math</i>" in body
with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    bib = root / "input.bib"
    bib.write_text("@misc{a, year={n.d.}}", encoding="utf8")
    sanitize_bib(bib, root / "clean.bib")
    assert (root / "clean.bib").read_text(encoding="utf8") == bib.read_text(encoding="utf8")

    source, book, pdf = root / "paper.md", root / "paper.typs", root / "paper.pdf"
    source.write_text("@import align\n@article\n# Test\n\n" + body, encoding="utf8")
    subprocess.run([sys.argv[1], "build", source, book], check=True)
    subprocess.run([sys.argv[1], "export", book, pdf, "--target", "595x842", "--format", "pdf"], check=True)
    with pymupdf.open(pdf) as doc:
        links = [link for page in doc for link in page.get_links()]
        assert len(links) == 3 and len({link["to"].y for link in links}) == 3, links
