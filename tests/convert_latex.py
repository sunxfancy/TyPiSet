"""Exercise the paper converter without requiring the local paper sources."""
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import patch

try:
    import pymupdf
    from PIL import Image
except ImportError:
    sys.exit(77)

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from papers.tools.convert_latex import (
    aligned_limits, Figures, fixed_grid, relative_grid, convert_body, convert_inline, expand_macros, flatten_inputs, sanitize_id, sanitize_bib, take_optional, strip_comments,
)


assert convert_inline(r"\MakeLowercase{ABC $X^{Y}$}", {}) == r"abc $X^{Y}$"
assert convert_inline(r"Let $ \alpha + b $ and $ c$ cost \$5.", {}) == r"Let $\alpha + b$ and $c$ cost \$5."
assert convert_inline(r"$ x\ $ and $$ y $$", {}) == r"$x\space{}$ and $$ y $$"
assert convert_inline("value $ > x$", {}) == "value $ > x$"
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
group = convert_body(r"""\begin{subequations}
\begin{eqnarray}x&=&y\label{one}\\a&<&b\end{eqnarray}
\end{subequations}""", {}, None)
assert "subequations" not in group and "@align" in group and r"x&=y\label{one}" in group
assert "a&<b" in group
assert convert_body(r"\begin{eqnarray*}x&=&y\end{eqnarray*}", {}, None).count(r"\nonumber") == 1
refs = convert_body(r"""\begin{thebibliography}{1}
\bibitem{key}\href@noop {}{\bibinfo{editor}{edited by \bibinfo{editor}{A}}}
\end{thebibliography}""", {}, None)
assert "@ref key edited by A" in refs
notes = convert_body(r"A\footnotemark B\footnote{two} C\footnotetext{one}", {}, None)
assert "A[^fn1] B[^fn2]" in notes and "[^fn1]: one\n[^fn2]: two" in notes

assert len({sanitize_id("eq:D_" + symbol) for symbol in ("+", "=", "=*", "<=*")}) == 4
adjacent = convert_body(r"FP-$4$$_{8,8}$ then \section[Short]{Long}\label{result}", {}, None)
assert "## Long {#result}" in adjacent and "\n$$\n" not in adjacent
bounds = convert_body(r"""
\begin{align}
a &= \min_{i\in I} a_i + \max_{j} b_j\\
b &= \inf_{x} f(x) + \sup_{y} g(y)
\end{align}
""", {}, None)
for operator in ("min", "max", "inf", "sup"):
    assert "\\" + operator + r"\limits_{" in bounds
explicit = r"\min\nolimits_{x} + \max\limits_{y} + \sup_{\substack{x\\ y}} + \frac{\inf_{z} z}{2}"
assert aligned_limits(explicit) == explicit
matrix_bounds = r"\begin{matrix}\min_{i} a_i & \sup_{j} b_j\end{matrix}"
assert aligned_limits(matrix_bounds) == matrix_bounds
assert aligned_limits(r"\textstyle \min_{i} a_i & = \max_{j} b_j") == (
    r"\textstyle \min_{i} a_i & = \max\limits_{j} b_j")
assert aligned_limits(bounds) == bounds
assert convert_inline(r"Choose $\min_{i} x_i$.", {}) == r"Choose $\min_{i} x_i$."
assert convert_body(r"\textit{One $x$ paragraph.}", {}, None).strip() == "<p><i>One $x$ paragraph.</i></p>"
assert convert_body(r"\textbf{A paragraph.}", {}, None).strip() == "<p><b>A paragraph.</b></p>"
assert convert_body(r"\textit{First} word.", {}, None).strip() == "<i>First</i> word."
assert convert_body(r"\textit{Nested}", {}, None, nested=True).strip() == "<i>Nested</i>"
assert convert_inline(r"\cite[p.~52]{key}", {}) == "[@key, p. 52]"
assert convert_inline(r"\citep[pp. 80--83]{book}", {}) == "[@book, pp. 80-83]"
assert convert_inline(r"\cite[pp. 8-2]{key}", {}) == "[@key]"
assert convert_inline(r"\cite[p. 9]{a,b}", {}) == "[@a; @b]"
assert convert_inline(r"Let $(x = f(a, b), y = g_{i,j})$.", {}) == (
    r"Let $(x = f(a, b),$ $y = g_{i,j})$.")
for inline in (r"$(a, b)$", r"$(x=1,y=2)$", r"$(x = 1, y)$", r"$(x = f(a=1, b=2))$",
               r"$(x=1, y=2, \{a=1, b=2\})$", r"$(x=1, y=2)(z=3, w=4)$",
               r"$(x = 1, y = [2,3)$", r"$(x = \left(a,b\right), y = 2)$",
               r"$(\displaystyle x = 1, y = 2)$", r"$$ (x=1, y=2) $$"):
    assert convert_inline(inline, {}) == inline
left_aligned = convert_body(r"""
\begin{align}
&u \gets x &a \label{step:u}\\
&v \gets y + z &b \label{step:v}
\end{align}
""", {}, None)
assert left_aligned.strip() == "@align\n  &u \\gets x \\quad a \\label{step-u}\n  &v \\gets y + z \\quad b \\label{step-v}"
multi = convert_body(r"\begin{align}x&=y&\text{when }z\\a&=b&c\end{align}", {}, None)
assert "&" not in multi and multi.count("$$") == 4 and r"\text{when }z" in multi
assert r"\label{eq-x}" in convert_body(r"\begin{gather}a=b\label{eq:x}\end{gather}", {}, None)
assert "item 2" in convert_body(
    r"See item \ref{two}. \begin{enumerate}\item A\item\label{two} B\end{enumerate}", {}, None)
ordinals = convert_body(r"""
Theorem~\ref{result}\ref{last}, item~\ref{alpha}.
\begin{enumerate}[\upshape (i)]
\item One\item Two\item Three\item\label{last} Four
\end{enumerate}
\begin{enumerate}[(A)]\item First\item\label{alpha} Second\end{enumerate}
""", {}, None)
assert "[#result](iv), item (B)" in ordinals, ordinals
assert "(iii) Three\n\n(iv) Four" in ordinals and "(B) Second" in ordinals
embedded = convert_body(r"""
See \cite{paper}.
\begin{thebibliography}{1}
\bibitem[Smith]{paper} \bibinfo{author}{A. Smith}. \newblock A title.
\end{thebibliography}""", {}, None)
assert "@ref paper A. Smith. A title." in embedded and "thebibliography" not in embedded
wide = convert_body(r"\begin{table}\caption{Many}\begin{tabular}{l*{18}{c}}" +
                    "head & " + " & ".join(f"H{i}" for i in range(18)) +
                    r"\\row & " + " & ".join(str(i) for i in range(18)) +
                    r"\end{tabular}\end{table}", {}, None)
assert wide.count("@table ") == 2 and wide.count("| row |") == 2 and "| H17 |" in wide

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
assert strip_comments("One\n % ignored\nTwo\n\nThree") == "One\nTwo\n\nThree"
assert strip_comments(r"cost 10\% % ignored") == r"cost 10\%"
assert "## Acknowledgments {#acknowledgments}" in convert_body(
    r"\begin{acks}Thanks.\end{acks}", {}, None)

panel = Image.new("RGB", (100, 50))
pair = r"\includegraphics[width=.45\linewidth]{a}\hspace{5pt}\includegraphics[width=0.45\linewidth]{b}"
grid, width = relative_grid(pair + r"\\" + pair + r"\\" + pair, [panel] * 6)
assert width == "100%" and grid.size == (1600, 1176)
stack = r"\includegraphics[width=\linewidth]{a}\\\includegraphics[width=.8\linewidth]{b}"
grid, width = relative_grid(stack, [panel] * 2)
assert grid.size == (1600, 1488)
assert relative_grid(pair, [panel]) is None
assert relative_grid(pair.replace(".45", ".6"), [panel] * 2) is None
assert relative_grid(pair.replace(r"\linewidth", "cm"), [panel] * 2) is None

row = r"\subfloat{\includegraphics[width=1in]{a}} \subfloat{\includegraphics[width=36bp]{b}}"
grid, width = fixed_grid(row + "\n\n" + row, [panel] * 4)
assert width == "113.00bp" and grid.size == (339, 249)
assert fixed_grid(row, [panel] * 2) is None
assert fixed_grid(row + "\n\n" + row, [panel] * 3) is None
assert fixed_grid(row + "\n\n" + row.replace("36bp", r"\linewidth"), [panel] * 4) is None

with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    figures = Figures(root, root / "figures")
    saved = figures.save(Image.new("RGB", (2000, 1800)), "grid.png")
    with Image.open(root / saved) as image:
        assert image.width * image.height * 3 <= 8 * 1024 * 1024

    resolved = figures.resolve("figures/GRID.png")
    assert resolved is not None and resolved.samefile(root / saved)
    (root / "part.tex").write_text("first\nsecond", encoding="utf8")
    assert "second" not in flatten_inputs(r"% \input{part}", root)
    for placement, prefix in [("h", "here-"), ("h!", "here-"), ("!h", "here-"),
                              ("htbp", ""), ("t", ""), ("b", "bottom-")]:
        inline = convert_body(r"See \ref{plot}." + "\n\n" +
                              r"\begin{figure}[" + placement + r"]\includegraphics{grid.png}"
                              r"\caption{Chart}\label{plot}\end{figure}", {},
                              Figures(root / "figures", root / "plots"))
        assert f"@figure #{prefix}plot " in inline and f"[#{prefix}plot]" in inline

    noted = convert_body(r"\begin{figure}\includegraphics{grid.png}"
                         r"\caption{Chart\footnotemark}\label{plot}\end{figure}"
                         r"\footnotetext{Source data.}", {},
                         Figures(root / "figures", root / "plots"))
    assert "@figure #plot Chart[^fn1]" in noted and "[^fn1]: Source data." in noted
    panels = convert_body(r"""\begin{figure}
\begin{subfigure}\includegraphics{grid.png}\caption{A}\label{fig:left}\end{subfigure}
\begin{subfigure}\includegraphics{grid.png}\caption{B}\label{fig:right}\end{subfigure}
\caption{Both}\label{fig:both}\end{figure}""", {}, Figures(root / "figures", root / "panels"))
    assert "#fig-left A" in panels and "#fig-right B" in panels
    # Blank lines delimit rows, even with horizontal fill on both sides.
    panel = (r"\begin{subfigure}[b]{.24\textwidth}\includegraphics{grid.png}"
             r"\caption{$x_{i}^{2}$}\label{fig:repeat}\end{subfigure}")
    row = panel + r"\hfill" + panel
    grouped = convert_body(r"\begin{figure}" + row + "\n\n" + row +
                           r"\caption{Both}\label{fig:grid}\end{figure}", {},
                           Figures(root / "figures", root / "panels"))
    assert "[columns=2]" in grouped and grouped.count("width=48%") == 4
    assert grouped.count(r"$x_{i}^{2}$") == 4 and grouped.count("#fig-repeat ") == 1
    assert len({line.split(" | ")[1] for line in grouped.splitlines() if " | " in line}) == 4

    bib = root / "input.bib"
    bib.write_text("@misc{a, year={n.d.}}", encoding="utf8")
    sanitize_bib(bib, root / "clean.bib")
    assert (root / "clean.bib").read_text(encoding="utf8") == bib.read_text(encoding="utf8")

    source, book, pdf = root / "paper.md", root / "paper.typs", root / "paper.pdf"
    Image.new("RGB", (90, 60), "blue").save(root / "figures" / "small.png")
    group = r"\begin{figure}" + "\n".join(
        r"\begin{subfigure}[t]{.32\textwidth}\includegraphics{small.png}\caption{" +
        name + r"}\end{subfigure}" for name in ("One", "Two", "Three", "Four", "Five", "Six")
    ) + r"\caption{Group}\label{fig:row}\end{figure}"
    grid = convert_body(group, {}, Figures(root / "figures", root / "figures"))
    assert "@panels #fig-row [columns=3]" in grid, grid
    source.write_text("@import figures\n@article\n# Panels\n\n" + grid, encoding="utf8")
    subprocess.run([sys.argv[1], "build", source, book], check=True)
    subprocess.run([sys.argv[1], "export", book, pdf, "--target", "360x640", "--format", "pdf"], check=True)
    with pymupdf.open(pdf) as doc:
        images = doc[0].get_image_info()
        assert len(images) == 6 and len({info["bbox"][1] for info in images}) == 2, images
        assert "Six" in doc[0].get_text()
    algorithm = convert_body(r"""
\begin{algorithm}[t]
\renewcommand{\algorithmicrequire}{\textbf{Input:}}
\caption{Search}\label{alg:test}
\begin{algorithmic}[1]
\Require Sorted array
\Ensure First index
\While{$x < y$}
  \State // compare
  \If{$x = 0$}
    \State \Return $x$ \Comment{found}
  \Else
    \State advance
  \EndIf
\EndWhile
\end{algorithmic}
\end{algorithm}
""", {}, None)
    assert "@algorithm #alg-test Search" in algorithm
    assert "    // compare\n    if $x = 0$" in algorithm
    assert "      return $x$ // found" in algorithm
    assert "    else\n      advance\n    endif\n  endwhile" in algorithm
    assert "renewcommand" not in algorithm
    source.write_text("@import algorithms\n@article\n# Search\n\n" + algorithm +
                      "\n@algorithm More\n  step // separate\n", encoding="utf8")
    subprocess.run([sys.argv[1], "build", source, book], check=True)
    subprocess.run([sys.argv[1], "export", book, pdf, "--target", "595x842", "--format", "pdf"], check=True)
    with pymupdf.open(pdf) as doc:
        text = " ".join(" ".join(page.get_text() for page in doc).split())
        assert "// compare" in text and "// found" in text and "Remark. separate" in text, text

    source.write_text("@import tables\n@article\n# Tables\n\n" + table + "\n" + wide, encoding="utf8")
    subprocess.run([sys.argv[1], "build", source, book], check=True)
    source.write_text("@import align\n@article\n# Nested\nSee " + r"\eqref{nested}" +
                      "\n\n@lemma\n  Identity\n\n  @align\n    " + r"x &= x\label{nested}", encoding="utf8")
    subprocess.run([sys.argv[1], "build", source, book], check=True)
    source.write_text("@import align\n@article\n# Test\n\n" + body, encoding="utf8")
    subprocess.run([sys.argv[1], "build", source, book], check=True)
    subprocess.run([sys.argv[1], "export", book, pdf, "--target", "595x842", "--format", "pdf"], check=True)
    with pymupdf.open(pdf) as doc:
        links = [link for page in doc for link in page.get_links()]
        assert len(links) == 3 and len({link["to"].y for link in links}) == 3, links

from papers.tools.bylines import bylines

assert bylines(r"\author{Alice\\East\And Bob\\West}", "neurips") == [
    "@author Alice", "@affiliation East", "@author Bob", "@affiliation West"]
assert bylines(r"\author{A}\affiliation{Shared}\author{B}\affiliation{Shared}", "revtex") == [
    "@author A$^{1}$, B$^{1}$", "@affiliation $^{1}$ Shared"]
assert bylines(r"\name{A}\address{East\\West}", "spconf") == [
    "@author A", "@affiliation East", "@affiliation West"]
assert bylines(r"\author{A}\author{B}\affiliation{East}\author{C}\affiliation{West}", "revtex") == [
    "@author A, B", "@affiliation East", "@author C", "@affiliation West"]

from papers.tools.convert_latex import convert_table

table = convert_table(r"\begin{tabular}{cc}Name & Value\\A & \textbf{High}\\\end{tabular}", {}, False)
assert "| A | High |" in table, table
assert bylines(r"\person{A}\lab{Test}", {"name": "person", "details": "lab"}) == [
    "@author A", "@affiliation Test"]

notes = []
assert bylines(r"\author{Alice\thanks{First.}\\East\And Bob\thanks{Second.}\\West}",
               {"name": "author", "separators": ["And"]}, notes=notes) == [
    "@author Alice[^thanks1]", "@affiliation East", "@author Bob[^thanks2]", "@affiliation West"]
assert notes == ["[^thanks1]: First.", "[^thanks2]: Second."]

from papers.tools.convert_latex import extract_footnotes

summary, definitions = extract_footnotes(r"Abstract.\footnote{Code.}", {}, prefix="summary")
assert summary == "Abstract.[^summary1]" and definitions == [("summary1", "Code.")]

assert convert_inline(r"Name\space Value", {}) == "Name Value"
assert convert_inline(r"$\space$ tail", {}) == r"$\space$ tail"
assert r"\ul" not in convert_table(
    r"\begin{tabular}{cc}A & B\\X & {\ul 42}\\\end{tabular}", {}, False)

appendices = convert_body(r"""
\section{Body}\label{main}
\appendix
\section{Proof}\label{proof}
\begin{equation}
\begin{aligned}
a &= b \\
  &= c \\
  &= d
\end{aligned}
\end{equation}
\section{Details}
\subsection{Setup}
""", {}, None)
assert "## Body {#main}" in appendices
assert "## Proof {.appendix} {#proof}" in appendices
assert "## Details {.appendix}" in appendices and "### Setup\n" in appendices
assert "@align" in appendices and appendices.count(r"\nonumber") == 2
assert r"\appendix" not in appendices and r"\begin{aligned}" not in appendices

from papers.tools.convert_latex import raster_width, resolve_wide_refs

with tempfile.TemporaryDirectory() as temp:
    raster = Path(temp) / "chart.png"
    transparent = Image.new("RGBA", (64, 64), (0, 0, 0, 0))
    transparent.putpixel((1, 1), (255, 0, 0, 128))
    transparent.save(raster)
    flattened = Figures(Path(temp), Path(temp) / "converted").raster("chart.png")
    assert flattened.getpixel((0, 0)) == (255, 255, 255)
    assert flattened.getpixel((1, 1)) == (255, 127, 127)
    Image.new("RGB", (600, 300)).save(raster, dpi=(300, 300))
    assert raster_width(r"\includegraphics[scale=0.5]{chart}", raster) == "72.00bp"
    assert raster_width(r"\includegraphics{chart}", raster) == "144.00bp"
    assert raster_width(r"\includegraphics[width=\linewidth]{chart}", raster) == "100%"
    Image.new("RGB", (600, 300)).save(raster)
    assert raster_width(r"\includegraphics{chart}", raster) == "100%"

pairs = resolve_wide_refs("""Corollaries [#one] and [#two]. Theorems [#a] and [#b].
Theorems [#a] and [#one]. Lemmas [#a] and [#b].
@corollary #one
@corollary #two
@theorem #a
@theorem #b""")
assert pairs.startswith("[##one, #two]. [##a, #b]."), pairs
assert "Theorems [#a] and [#one]. Lemmas [#a] and [#b]." in pairs
links = resolve_wide_refs("""Figure [#plot], Figure [#part], Table [#data].
Figure [#unknown] and Table [#plot].
@panels #wide-plot Results
  a.png | #part A
  b.png | #other B
@table #data Values
""")
assert links.startswith("[#wide-plot], [#part], [#data].\nFigure [#unknown] and Table [#wide-plot].")

from papers.tools.convert_latex import expand_year_citations

assert expand_year_citations(
    r"\brief{a,b} \brief{other}", r"\let\brief\citeyearpar",
    r"\bibitem[{One(2004)}]{a} A. \bibitem[{Two(2020{\natexlab{b}})}]{b} B."
) == r"(2004, 2020b) \brief{other}"
row = " & ".join(["Method", ""] + [str(i) for i in range(15)])
compact = convert_table(r"\begin{tabular}{l*{16}{c}}" + row + r"\\" + row + r"\end{tabular}", {}, True)
assert compact.count("@table ") == 1 and compact.count("| 14 |") == 2, compact
for label in ("before", "after"):
    env = r"\begin{aligned}a&=b\\&=c\end{aligned}"
    key = r"\label{eq:sum}"
    numbered = convert_body(r"\begin{equation}" + (key + env if label == "before" else env + key)
                              + r"\end{equation}", {}, None)
    assert "@align" in numbered and numbered.count(r"\label{eq-sum}") == 1

values = " & ".join(["Long method (2024)", ""] + ["95.6"] * 15)
matrix = convert_table(r"\begin{tabular}{l*{16}{c}}" + row + r"\\" + values + r"\end{tabular}", {}, True)
assert "widths: 2*" + ",auto" * 15 in matrix
assert matrix.count("95.6") == 15

from papers.tools.convert_latex import academic_environments, academic_settings

envs = academic_environments(r"""
\newtheorem{claim}{Lemma}
\newdefinition{term}{Definition}
\newtheorem{local}{Theorem}[section]
% \newtheorem{unused}{Example}
""")
assert envs == {"claim": "lemma", "term": "definition"}
assert "@set lemma scope=document counter=lemma" in academic_settings(envs)
statements = convert_body(r"""
\begin{claim}\label{first}Statement.\end{claim}
\begin{proof}[Proof of Lemma \ref{first}]Immediate.\end{proof}
""", {}, None, environments=envs)
assert "@lemma #first\n  Statement." in statements, statements
assert "@proof !Proof of [#first]\n  Immediate." in statements, statements

targets = "## Methods {#methods}\n\nSection [#methods], Fig. [#data]\n@figure #data Caption"
assert "[§methods], [#data]" in resolve_wide_refs(targets, numbered_sections=True)
assert "Section [#methods]" in resolve_wide_refs(targets)
assert not convert_body(r"\renewcommand{\thefigure}{A.\arabic{figure}}", {}, None).strip()

assert raster_width(r"\includegraphics[width=.9\columnwidth]{a}", None) == "90%"
assert raster_width(r"\includegraphics[width=1.4\columnwidth]{a}", None,
                    wide=True, column_fraction=.48) == "67%"
assert raster_width(r"\includegraphics[width=.3\textwidth]{a}", None,
                    column_fraction=.48) == "62%"

part = convert_body(r"""\clearpage\setcounter{figure}{0}
\onecolumngrid\begin{center}{\large\bf Additional experiments}\end{center}
\setcounter{page}{1}\twocolumngrid
\subsection{Methods}Text""", {}, None)
assert "## Additional experiments {.appendix}" in part and "### Methods" in part
assert "clearpage" not in part and "setcounter" not in part

inline_table = r"""\begin{table}\begin{tabular}{cc}A&B\\C&D\end{tabular}
\caption{Data}\label{tab:data}\end{table}"""
joined = convert_body("Before.\n" + inline_table + "\nAfter.\n\nNext.", {}, None)
assert "Before. After." in joined and joined.index("@table") < joined.index("Next.")
separate = convert_body("Before.\n" + inline_table + "\n\nAfter.", {}, None)
assert separate.index("Before.") < separate.index("@table") < separate.index("After.")
hidden = convert_body("Before.\n\\iffalse\nHidden.\n\\fi\nAfter.", {}, None)
assert "Before. After." in hidden

assert raster_width(r"\includegraphics[width=.85\linewidth, keepaspectratio]{f}", None) == "85%"
assert convert_inline(r"\begingroup Example\endgroup", {}) == "Example"
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    with pymupdf.open() as doc:
        page = doc.new_page(width=500, height=100)
        page.draw_rect(pymupdf.Rect(225, 25, 275, 75), fill=(1, 0, 0))
        page.set_cropbox(pymupdf.Rect(200, 0, 300, 100))
        doc.save(root / "cropped.pdf")
    figures = Figures(root, root / "plots")
    crop = figures.raster("cropped.pdf")
    with patch("shutil.which", return_value=None):
        fallback = figures.raster("cropped.pdf")
    for image in (crop, fallback):
        assert image.size == (195, 195)
        assert image.getpixel((97, 97)) == (255, 0, 0)
        assert image.getpixel((0, 0)) == (255, 255, 255)

braced = convert_body(r"""
\begin{algorithm}[t]
\SetKwInOut{Input}{Input}
\caption{Scan}
\label{alg:scan}
\Input{Items}
\For{$i=1$ to $n$}{
  \tcp{visit each item}
  \textit{Visit} $i$
}
\end{algorithm}
""", {}, None)
assert "@algorithm #alg-scan Scan" in braced and "  in: Items" in braced
assert "  for $i=1$ to $n$\n    // visit each item" in braced and "  endfor" in braced
assert "[§methods]" in resolve_wide_refs("## Methods {#methods}\n([#methods])", numbered_sections=True)

heading_note = convert_body(r"\section{A title\footnote{Explanation.}}\label{main}", {}, None)
assert "## A title[^fn1] {#main}" in heading_note and "[^fn1]: Explanation." in heading_note

resized = convert_body(r"""\begin{table}
\caption{Measured data}
\resizebox{.9\linewidth}{!}{
\begin{tabular}{ll}
Method & Value \\
A long method name & 3 \\
\end{tabular}}
\end{table}""", {}, None)
assert "  fit: natural\n  width: 90%" in resized, resized

formatted_envs = academic_environments(r"""
\newtheorem{statement}{\hspace{0pt}\bf Theorem}
\newtheorem{result}{\itshape Lemma}
\newtheorem{local}{\bfseries Definition}[section]
""")
assert formatted_envs == {"statement": "theorem", "result": "lemma"}
appendix_link = resolve_wide_refs(
    "## Supplement {.appendix}\n### Details {#details}\nSee Appendix [#details].",
    numbered_sections=True)
assert "See [§details]." in appendix_link
assert resolve_wide_refs("Appendix [#unknown]", numbered_sections=True) == "Appendix [#unknown]"

with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    plots = Figures(root, root / "figures")
    image = Image.new("RGB", (120, 90), "white")
    image.paste("black", (5, 6, 110, 60))
    image.save(root / "plot.png")
    figure = r"""\begin{figure}
    \includegraphics[width=\linewidth]{plot.png}
    \vspace{-8mm}
    \caption{Plot}\label{fig:test}
    \end{figure}"""
    for skip, expected in [("8mm", 90), ("-0pt", 90), ("-8mm", 61)]:
        convert_body(figure.replace("-8mm", skip), {}, plots)
        with Image.open(root / "figures/fig-test.png") as saved:
            assert saved.height == expected
            assert saved.getpixel((109, 59)) == (0, 0, 0)

    dense = convert_body(r"""\begin{table}
    \caption{Measurements}\label{tab:sample}
    \setlength{\tabcolsep}{2pt}
    \begin{tabular}{lc}
    Region & Value \\
    North & 12 \\
    \end{tabular}
    \end{table}""", {}, None)
    assert "@table #tab-sample {.compact} Measurements" in dense, dense
    source, style = root / "demo.md", root / "demo.scss"
    source.write_text("@import tables\n" + dense + "\n\nSee [#tab-sample].")
    style.write_text("table.compact { font-size: 7pt; }")
    book, pdf = root / "demo.typs", root / "demo.pdf"
    subprocess.run([sys.argv[1], "build", source, book, "--style", style], check=True)
    subprocess.run([sys.argv[1], "export", book, pdf, "--target", "360x640", "--format", "pdf"], check=True)
    with pymupdf.open(pdf) as doc:
        assert "compact" not in doc[0].get_text()
        assert any(s["text"] == "North" and abs(s["size"] - 7) < 0.1
                   for b in doc[0].get_text("dict")["blocks"] for l in b["lines"] for s in l["spans"])

from papers.tools.convert_latex import academic_declarations
shared, settings = academic_declarations(r"""
\newtheorem{result}{Theorem}[section]
\newtheorem{claim}[result]{Lemma}
\newtheorem{ask}{Question}
\newtheorem{problem}{Open Problem}
""")
assert shared == dict(result="theorem", claim="lemma", ask="question", problem="openproblem"), shared
assert set(settings.splitlines()) == {
    "@set theorem scope=section counter=theorem",
    "@set lemma scope=section counter=theorem",
    "@set question scope=document counter=question",
    "@set openproblem scope=document counter=openproblem",
}, settings
assert "@question #one" in convert_body(
    r"\begin{ask}\label{one}Why?\end{ask}", {}, None, environments=shared)
assert "In [§methods]" in resolve_wide_refs(
    "## Methods {#methods}\n\nIn section [#methods]", numbered_sections=True)

columns = convert_body(r"""
See \ref{last}.
\begin{multicols}{2}
\begin{enumerate}[\upshape (a)]
\item $x$,
\item $y$,
\item $z$,
\item\label{last} $w$.
\end{enumerate}
\end{multicols}
""", {}, None)
assert "See (d)." in columns and "multicols" not in columns, columns
assert r"\mathrm{(a)}\quad x, & \mathrm{(c)}\quad z," in columns, columns
assert r"\mathrm{(b)}\quad y, & \mathrm{(d)}\quad w." in columns, columns
from papers.tools.convert_latex import math_columns
mixed = r"\begin{multicols}{2}\begin{enumerate}\item Text\item $y$\end{enumerate}\end{multicols}"
assert math_columns(mixed) == mixed

wrapped_proof = convert_body(r"""
\begin{proof}
A result\footnote{See the proof.} follows.
\begin{multline*}
a+b\\
=c+d.\qedhere
\end{multline*}
\end{proof}
""", {}, None, environments={"claim": "lemma"})
assert "result[^fn1]" in wrapped_proof and "[^fn1]: See the proof." in wrapped_proof
assert wrapped_proof.count("$$") == 4 and r"\qedhere" not in wrapped_proof, wrapped_proof
assert "multline" not in wrapped_proof and "=c+d." in wrapped_proof

from papers.tools.convert_latex import case_operator_style

operator = r"\sum_i a_i+\begin{cases}\sum_i x_i & x>0 \\ \displaystyle\sum_j b_j & y \\ \prod_n z_n & z\end{cases}"
styled = case_operator_style(operator)
assert styled.startswith(r"\sum_i a_i+\begin{cases}\textstyle\sum_i")
assert r"\displaystyle\sum_j" in styled and r"\textstyle\prod_n" in styled
assert case_operator_style(styled) == styled
assert case_operator_style(r"\begin{cases}x^{\sum_i y_i}\end{cases}") == r"\begin{cases}x^{\sum_i y_i}\end{cases}"

configured = convert_body(r"""
See Algorithm~\ref{alg:update}.
\begin{algorithm}
\caption{Update}
\label{alg:update}
\Args{$x, \text{weight}_{i}$}
\Result{$y$}
\annotation{Initialize}
\For{$i=1,\ldots,n$}{
\text{If $x$ converges}, {break}
}
\end{algorithm}
""", {}, None, preamble=r"""
% \SetKwInput{Args}{Output}
\SetKwInput{Args}{Input}
\SetKwInput{Result}{Output}
\SetCommentSty{annotation}
""")
assert "See [#alg-update]" in configured, configured
assert r"in: $x, \text{weight}_{i}$" in configured and "out: $y$" in configured
assert "// Initialize" in configured and "    If $x$ converges, break" in configured
assert "  endfor" in configured
for option in ("vlined", "noend"):
    nested = convert_body(r"""
\begin{algorithm}
\caption{Nested}
\For{outer}{
\While{inner}{
work
}
next
}
done
\end{algorithm}
""", {}, None, preamble=r"\usepackage[ruled, " + option + r"]{algorithm2e}\SetKwInput{Args}{Input}")
    assert "      work\n    next\n  done" in nested, nested
    assert "endwhile" not in nested and "endfor" not in nested
mapping = convert_body(r"\begin{align}r \mapsto T(r).\end{align}", {}, None)
assert r"r &\mapsto T(r)." in mapping, mapping
with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "algorithm.md"
    source.write_text("@import algorithms\n@import align\n@article\n# Update\n\n" +
                      configured + "\n\n" + mapping + "\n\n@align\n  x &= y\n")
    subprocess.run([sys.argv[1], "build", source, source.with_suffix(".typs")], check=True)
    pdf = source.with_suffix(".pdf")
    subprocess.run([sys.argv[1], "export", source.with_suffix(".typs"), pdf,
                    "--target", "595x842", "--format", "pdf"], check=True)
    with pymupdf.open(pdf) as doc:
        rendered = doc[0].get_text()
        assert "(1)" in rendered and "(2)" in rendered, rendered

list_source = r"""\begin{itemize}
\item First.

Another paragraph.
\begin{align}x &= y \label{eq:test}\end{align}
After the equation.
\item Second.
$$a=b$$
Still second.
\end{itemize}

Ordinary prose."""
continued = convert_body(list_source, {}, None)
assert continued.count('class="list-continuation"') == 3, continued
assert '- First.' in continued and '- Second.' in continued
assert r'\label{eq-test}' in continued and continued.strip().endswith("Ordinary prose.")
assert "list-continuation" not in convert_body(list_source, {}, None, nested=True)
with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "continued.md"
    source.write_text("@import align\n@article\n# Lists\n\n" + continued)
    book, pdf = source.with_suffix(".typs"), source.with_suffix(".pdf")
    style = Path(__file__).resolve().parents[1] / "examples/article-print.scss"
    subprocess.run([sys.argv[1], "build", source, book, "--style", style], check=True)
    subprocess.run([sys.argv[1], "export", book, pdf, "--target", "612x792",
                    "--format", "pdf"], check=True)
    with pymupdf.open(pdf) as doc:
        starts = {word[4]: word[0] for word in doc[0].get_text("words")}
        for word in ("Another", "After", "Still"):
            assert abs(starts[word] - 97) < 1, starts
        assert abs(starts["Ordinary"] - 87) < 1, starts
