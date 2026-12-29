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
        assert link["uri"] in labels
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
        result.append((link["uri"], "".join(chars), tuple(box)))
    return result


cli = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    doi = "10.1093/" + "/".join(f"segment{i:03d}" for i in range(30))
    repo = "https://github.com/example/research-project/tree/main/reproduction"
    data = "https://zenodo.org/records/123456"
    labels = {"https://doi.org/" + doi: doi, repo: repo, data: data}
    target = "https://doi.org/10.1234/study(2026)/" + "a" * 120
    label = "source code and detailed measurement instructions for reproducing the experiment"
    labels[target] = label
    note_url = "https://github.com/elite-lang/Lex"
    labels[note_url] = "lexer source and instructions for building the scanner from source"
    source = root / "article.md"
    source.write_text("@article\n@page 300 160 18 2 10\n@page 180 180 18 1 12\n"
                      f"# Paper\nRead [{label}]({target}) before running. See [@a].[^code]\n\n"
                      f"[^code]: See [{labels[note_url]}]({note_url}).\n\n@ref a Article. DOI " + doi + "; Code " + repo + ", Data (" + data + ").", encoding="utf8")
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
                pieces.extend(links)
            assert len(pieces) >= 3
            for uri, label in labels.items():
                actual = "".join(t for u, t, _ in pieces if u == uri)
                assert actual.replace(" ", "") == label.replace(" ", ""), pieces
            for address in (target, note_url):
                assert sum(u == address for u, _, _ in pieces) >= 2
