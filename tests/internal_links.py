"""Verify same-page and cross-page labels in full and indexed exports."""
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)


def destinations(page):
    result = {}
    for link in page.get_links():
        assert link["kind"] == fitz.LINK_GOTO
        label = ""
        for block in page.get_text("rawdict")["blocks"]:
            for line in block.get("lines", []):
                for span in line["spans"]:
                    for char in span["chars"]:
                        box = fitz.Rect(char["bbox"])
                        if link["from"].contains((box.tl + box.br) / 2):
                            label += char["c"]
        assert label and label not in result
        result[label] = (link["page"], link["to"])
    return result


cli = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    source = root / "paper.md"
    source.write_text("""@article
@page 280 540 18 1 11
@page 612 792 45 2 10
# Study

## Design {#plan}

See [local setup](#setup) and [later findings](#results).

1. Prepare {#setup}

## Results {#results}

Return to <a href="#plan">study design</a> or [this section](#results).
""", encoding="utf8")
    style = root / "paper.scss"
    style.write_text("section#results > h2 {break-before: page;}", encoding="utf8")
    book = root / "paper.typs"
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    for size in ("280x540", "612x792"):
        def export(name, *args):
            path = root / name
            subprocess.run([cli, "export", book, path, "--target", size,
                            "--format", "pdf", *args], check=True)
            return fitz.open(path)

        with export("full.pdf") as full:
            assert len(full) == 2
            for i, (local, remote, target) in enumerate([
                    ("local setup", "later findings", "Results"),
                    ("this section", "study design", "Design")]):
                links = destinations(full[i])
                assert set(links) == {local, remote}, links
                assert links[local][0] == i and links[remote][0] == 1 - i
                heading = full[1-i].search_for(target)[0]
                assert abs(links[remote][1].y - heading.y0) < 6
                with export("page.pdf", "--page", str(i + 1)) as single:
                    assert destinations(single[0]) == {local: (0, links[local][1])}
                    assert single[0].get_pixmap().digest == full[i].get_pixmap().digest
