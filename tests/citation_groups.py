"""Check citation labels, link destinations and standalone page annotations."""
from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)

cli, samples = map(Path, sys.argv[1:])
source = (samples / "citation-groups.md").read_text(encoding="utf8")
titles = ["Education", "Literate", "Fundamental"]
order = [0, 1, 2, 1, 0, 1, 2]


def locations(doc):
    result = []
    for page in doc:
        for link in page.get_links():
            if link["kind"] == fitz.LINK_GOTO:
                dest = link["page"], round(link["to"].y, 2)
                if not result or result[-1] != dest:
                    result.append(dest)
    return result


with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    for style, compact in (("numeric", False), ("numeric", True), ("author-year", True)):
        css = root / "ranges.scss"
        css.write_text("p { typiset-citation-ranges: compact; }" if compact else "", encoding="utf8")
        compressed = compact and style == "numeric"
        expected = order[:-2] + [2] if compressed else order
        md = root / "groups.md"
        md.write_text(source.replace("@cite-style numeric", "@cite-style " + style), encoding="utf8")
        book = root / "groups.typs"
        subprocess.run([cli, "build", md, book, "--style", css, "--bib", samples / "references.bib"], check=True)
        for size in ("595x842", "240x360"):
            def export(file, *args):
                path = root / file
                subprocess.run([cli, "export", book, path, "--target", size, "--format",
                                "pdf", *args], check=True)
                return fitz.open(path)

            with export("full.pdf") as doc:
                text = " ".join(" ".join(p.get_text() for p in doc).split())
                assert ("[1]-[3]" if compressed else "[1], [2], [3]" if style == "numeric" else
                        "(Hopper, 1952; Knuth, 1984; Knuth, 1997)") in text, text
                assert ("[2, pp. 97-99]" if style == "numeric" else
                        "Knuth, 1984, pp. 97-99") in text, text
                locator_hits = [(page, rect) for page in doc for rect in page.search_for("97-99")]
                assert len(locator_hits) == 1, locator_hits
                page, rect = locator_hits[0]
                targets = locations(doc)
                assert any(link["kind"] == fitz.LINK_GOTO and
                           link["from"].contains((rect.tl + rect.br)/2) and
                           (link["page"], round(link["to"].y, 2)) == targets[1]
                           for link in page.get_links()), rect
                assert len(targets) == len(expected), targets
                assert len(set(targets)) == 3, targets
                assert targets == [targets[i] for i in expected], targets
                for i, (n, y) in enumerate(targets[:3]):
                    hits = doc[n].search_for(titles[i])
                    assert hits and any(-4 < box.y0-y < 65 for box in hits), (targets, hits)
                for n, page in enumerate(doc):
                    with export("one.pdf", "--page", str(n+1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest
                        local = [link for link in page.get_links() if link.get("page") == n]
                        assert len(local) == sum(link.get("page") == 0 for link in one[0].get_links())

    # The first link in reading order is the third bibliography entry.
    css.write_text("h1 { typiset-bib-order: author; }", encoding="utf8")
    md.write_text(source.replace("A program has", "Read [@knuth1997] first. A program has"),
                  encoding="utf8")
    subprocess.run([cli, "build", md, book, "--style", css, "--bib", samples / "references.bib"], check=True)
    for size in ("595x842", "240x360"):
        with export("sorted.pdf") as doc:
            assert "Read [3] first." in " ".join(doc[0].get_text().split())
            targets = locations(doc)
            assert targets[0] == targets[3] == targets[-1]
            assert targets[1] < targets[2] < targets[0]
            n, y = targets[0]
            assert any(-4 < box.y0-y < 65 for box in doc[n].search_for("Fundamental"))
