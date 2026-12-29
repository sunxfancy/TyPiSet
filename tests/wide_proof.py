"""Check full-width theorem geometry, following columns and mobile formula bounds."""
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)

cli, samples = map(Path, sys.argv[1:])
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    for venue, margin in (("ieee", 45), ("acm", 54)):
        book = root / "wide.typs"
        subprocess.run([cli, "build", samples / "wide-proof.md", book, "--style",
                        samples / (venue + ".scss")], check=True)
        for size in ("612x792", "280x540"):
            def export(filename, *options):
                path = root / filename
                subprocess.run([cli, "export", book, path, "--target", size,
                                "--format", "pdf", *options], check=True)
                return fitz.open(path)

            with export("full.pdf") as doc:
                page = doc[0]
                theorem = page.search_for("Theorem 1.1 (")[0]
                assert any(link.get("page") == 0 and abs(link["to"].y - theorem.y0) < 5
                           for link in page.get_links())
                start = page.search_for("For two")[0].y0
                desktop = size == "612x792"
                end = page.search_for("Proof.")[0].y0 if desktop else page.rect.height
                formula = [o["rect"] for o in page.get_drawings() if start < o["rect"].y0 < end]
                inset = margin if desktop else 18
                assert formula and all(r.x0 >= inset-1 and r.x1 <= page.rect.width-inset+1
                                       for r in formula)
                if desktop:
                    assert len(doc) == 1
                    lines = [line for block in page.get_text("dict", flags=0)["blocks"]
                             for line in block.get("lines", [])]
                    for prefix in ("For two", "Multiply"):
                        rect = next(line["bbox"] for line in lines
                                    if line["spans"][0]["text"].startswith(prefix))
                        assert rect[0] == margin and rect[2] > 400
                    left, right = (page.search_for(t)[0] for t in ("For three", "The larger"))
                    assert end < left.y0 and left.x1 < 306 < right.x0
                for i, original in enumerate(doc):
                    with export("one.pdf", "--page", str(i+1)) as single:
                        assert original.get_pixmap().digest == single[0].get_pixmap().digest
