"""Verify text and hit areas for DOI links across columns and page records."""
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)


def fragments(page):
    result = []
    for link in page.get_links():
        if link["kind"] != fitz.LINK_URI:
            continue
        assert link["uri"] == "https://doi.org/" + doi
        box = link["from"]
        assert page.rect.contains(box) and not box.is_empty
        chars = []
        for block in page.get_text("rawdict")["blocks"]:
            for line in block.get("lines", []):
                for span in line["spans"]:
                    for char in span["chars"]:
                        rect = fitz.Rect(char["bbox"])
                        if box.contains((rect.tl + rect.br) / 2):
                            chars.append(char["c"])
        assert chars
        result.append(("".join(chars), tuple(box)))
    return result


cli = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    doi = "10.1093/" + "/".join(f"segment{i:03d}" for i in range(30))
    source = root / "article.md"
    source.write_text("@article\n@page 300 160 18 2 10\n@page 180 180 18 1 12\n"
                      "# Paper\nSee [@a].\n@ref a Article. DOI " + doi + ".", encoding="utf8")
    book = root / "article.typs"
    subprocess.run([cli, "build", source, book], check=True)
    for size in ("180x180", "300x160"):
        def export(name, *args):
            path = root / name
            subprocess.run([cli, "export", book, path, "--target", size, "--format", "pdf",
                            *args], check=True)
            return fitz.open(path)

        with export("full.pdf") as doc:
            pieces = []
            for i, page in enumerate(doc):
                links = fragments(page)
                with export("single.pdf", "--page", str(i + 1)) as single:
                    assert fragments(single[0]) == links
                pieces.extend(text for text, box in links)
            assert len(pieces) >= 3
            assert "".join(pieces) == doi, pieces
