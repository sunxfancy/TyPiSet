"""Compare long split notes across full and random-access article exports."""
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)

cli = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    source = root / "sample.md"
    tokens = [f"note{i:04}" for i in range(800)]
    source.write_text(
        "@article\n@page 420 220 18 2 10\n@page 180 180 15 1 10\n"
        "# Measurement protocol\nOrigin[^x].\n\nFollowing text.\n\n[^x]: " + " ".join(tokens),
        encoding="utf8")
    book = root / "sample.typs"
    subprocess.run([cli, "build", source, book], check=True)
    for size in ("420x220", "180x180"):
        def export(path, *opts):
            subprocess.run([cli, "export", book, path, "--target", size, "--format", "pdf",
                            *opts], check=True, capture_output=True)
            return fitz.open(path)

        with export(root / "full.pdf") as doc:
            assert len(doc) >= 3
            seen = []
            for i, page in enumerate(doc):
                words = page.get_text("words")
                seen.extend(w[4] for w in words if w[4].startswith("note"))
                assert all(0 <= w[0] < w[2] <= page.rect.width and
                           0 <= w[1] < w[3] <= page.rect.height for w in words)
                with export(root / "single.pdf", "--page", str(i+1)) as part:
                    assert part[0].get_text() == page.get_text()
                    assert part[0].get_pixmap().digest == page.get_pixmap().digest
                    if page.search_for("Origin"):
                        assert part[0].search_for("note0000")
                        assert any(l.get("page") == 0 for l in part[0].get_links())
            assert seen == tokens

    # Several calls on one line must never interleave their note bodies.
    second = [f"tail{i:04}" for i in range(90)]
    source.write_text("@article\n@page 420 220 18 2 10\n@page 180 180 15 1 10\n"
                      "# Notes\nSee[^a][^b][^c].\n\n[^a]: " + " ".join(tokens) +
                      "\n[^b]: Middle detail.\n[^c]: " + " ".join(second), encoding="utf8")
    subprocess.run([cli, "build", source, book], check=True)
    for size in ("420x220", "180x180"):
        with export(root / "calls.pdf") as doc:
            seen = []
            for page in doc:
                seen.extend(w[4] for w in page.get_text("words")
                            if w[4].startswith(("note", "tail", "Middle")))
                with export(root / "call.pdf", "--page", str(page.number+1)) as part:
                    assert part[0].get_pixmap().digest == page.get_pixmap().digest
                    assert all(link.get("page") == 0 for link in part[0].get_links())
            assert seen == tokens + ["Middle"] + second, seen[:12]
            assert doc[0].search_for("note0000")
            middle, = [page.number for page in doc if page.search_for("Middle")]
            assert middle > 0
            assert any(link.get("page") == middle for link in doc[0].get_links())
            assert any(link.get("page") == 0 for link in doc[middle].get_links())
