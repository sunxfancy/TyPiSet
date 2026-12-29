"""Exercise @page shorthand, side overrides and indexed page geometry."""
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)

cli = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    md, scss, book = (root / f"paper.{ext}" for ext in ("md", "scss", "typs"))
    md.write_text("@article\n# Paper\nAlpha\n\nBeta\n\nGamma\n\nDelta\n", encoding="utf8")

    def build(edges, valid=True):
        scss.write_text(
            "@page paper { size:420pt 360pt; column-count:2; font-size:10pt; gutter:12pt;"
            + edges + " } h1 {column-gap:16pt;typiset-running-head:title;}"
            "p:nth-of-type(2),p:nth-of-type(4){break-before:column;}"
            "p:nth-of-type(3){break-before:page;}", encoding="utf8")
        result = subprocess.run([cli, "build", md, book, "--style", scss], capture_output=True)
        assert (result.returncode == 0) == valid, (edges, result.stderr)

    def export(name, *args):
        path = root / name
        subprocess.run([cli, "export", book, path, "--target", "420x360",
                        "--format", "pdf", *args], check=True)
        return fitz.open(path)

    for rule, top, right, bottom, left in [
        ("margin:36pt;", 36, 36, 36, 36),
        ("margin:36pt 28pt;", 36, 28, 36, 28),
        ("margin:36pt 28pt 50pt;", 36, 28, 50, 28),
        ("margin:36pt 28pt 50pt 60pt;", 36, 28, 50, 60),
        ("margin-left:40pt;margin:36pt 28pt;margin-bottom:50pt;", 36, 28, 50, 28),
        ("margin-left:60pt;margin-right:28pt;margin-top:36pt;margin-bottom:50pt;", 36, 28, 50, 60),
    ]:
        build(rule)
        with export("full.pdf") as doc:
            assert len(doc) == 2
            for n, page in enumerate(doc):
                positions = {span["text"]: span["origin"] for block in page.get_text("dict")["blocks"]
                             for line in block["lines"] for span in line["spans"]}
                x = left + (0 if n else 12)
                width = 420 - left - right - 12
                first, second = [("Alpha", "Beta"), ("Gamma", "Delta")][n]
                assert positions[first][0] == x, (rule, positions)
                assert positions[second][0] == x + (width + 16) // 2, (rule, positions)
                assert positions[str(n+1)] == (x + (width - 4) // 2, 360 - bottom // 2)
                if n:
                    assert positions["Paper"][1] < top
                    assert positions[first][1] == top + 10
                with export("indexed.pdf", "--page", str(n+1)) as indexed:
                    assert indexed[0].get_pixmap().digest == page.get_pixmap().digest
    for invalid in ("margin:20pt 22pt 24pt 26pt 28pt;", "margin-top:10pt;",
                    "margin:10pt -2pt;", "margin:10pt 400pt;", "margin:320pt 12pt 50pt;"):
        build(invalid, False)
