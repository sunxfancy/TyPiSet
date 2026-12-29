"""Inspect complete conference exports, including build-time review variants."""
import sys
import subprocess
import tempfile
from pathlib import Path
import xml.etree.ElementTree as ET

try:
    import fitz
except ImportError:
    sys.exit(77)

path = Path(sys.argv[1])
width, height = map(int, sys.argv[2].split("x"))
ieee = path.name.startswith("ieee")
review = "review" in path.name
with fitz.open(path) as doc:
    assert len(doc) > 0
    xml = doc.get_xml_metadata()
    root = ET.fromstring(xml)
    dc = "{http://purl.org/dc/elements/1.1/}"
    def field(name):
        return list(root.find(".//" + dc + name).itertext())
    authors = ["Mira Rao", "Eli Chen"] if ieee else ["Noor Patel and Lin Wu"]
    if review:
        assert all(name not in xml for name in ["Mira Rao", "Eli Chen", "Noor Patel", "Lin Wu"])
        authors = ["Anonymous Author(s)"]
    assert field("creator") == authors
    assert doc.metadata["author"] == "; ".join(authors)
    assert field("title") == [doc.metadata["title"]]
    assert field("description") == [doc.metadata["subject"]]
    assert field("subject") == doc.metadata["keywords"].split(", ")
    assert field("title")[0].startswith("Sizing" if ieee else "Preserving")
    text = " ".join(" ".join(p.get_text() for p in doc).split())
    assert "Abstract" in text and "references" in text.lower(), text[-500:]
    assert "I. INTRODUCTION" in text if ieee else "CCS Concepts" in text
    if ieee:
        assert ("DemoGrant42" in text) == (not review)
        assert ("Withheld for anonymous review." in text) == review
        assert "DemoGrant42" not in xml
        cited = next(p for p in doc if p.search_for("At a shared"))
        note = cited.search_for("The timestamps")[0]
        marker = cited.search_for("write.[1]")[0]
        assert marker.y1 < note.y0 and note.y1 > height * 0.78
        if width >= 595:
            assert (note.x0 < width/2) == (marker.x0 < width/2)
        assert any(link["from"].intersects(marker) and link.get("page") == cited.number
                   for link in cited.get_links())
        assert "A. Timing assumptions" in text and "B. Tightness" in text
        assert "A. Failure outside the bound" in text and "REFERENCES" in text
    toc = doc.get_toc()
    assert toc[0][:2] == [1, "I. INTRODUCTION" if ieee else "1 Introduction"]
    if not ieee:
        assert [title for _, title, _ in toc[-5:-1]] == [
            "5 Conclusion", "Data availability", "Appendix A Reproduction",
            "Appendix B Numerical check"], toc
    assert toc[-1][1].lower() == "references"
    assert any(level == 2 for level, _, _ in toc)
    for level, title, number in toc:
        assert 1 <= number <= len(doc)
        assert title in " ".join(doc[number-1].get_text().split()), (title, number)
    assert any(p.get_links() for p in doc), "missing cross-reference links"
    assert ("Anonymous Author(s)" in text) == review
    assert ("ACM Reference Format" in text) == (not ieee and not review)
    for identity in (("Mira Rao", "Eli Chen", "Example Institute", "Example College") if ieee else
                     ("Noor Patel", "Lin Wu", "Example University")):
        assert (identity in text) != review, identity
    if ieee and not review:
        left = doc[0].search_for("Mira Rao")[0]
        right = doc[0].search_for("Eli Chen")[0]
        if width >= 595:
            assert left.x1 < width/2 < right.x0 and abs(left.y0-right.y0) < 1
        else:
            assert left.y1 < right.y0
    if review:
        assert "example.org" not in text
    serial = 0
    sides = set()
    for page in doc:
        spans = [s for block in page.get_text("dict", flags=0)["blocks"]
                 for row in block.get("lines", []) for s in row["spans"]]
        for label in (s for s in spans if s["color"] == 0x666666 and s["size"] == 6):
            serial += 1
            assert review and label["text"] == str(serial), (serial, label)
            x, y = label["origin"]
            second = x > width/2
            sides.add(second)
            assert x < 54 or x > width-54
            assert any(s["size"] > 6 and abs(s["origin"][1]-y) < 1 and
                       (width == 540 or (s["origin"][0] > width/2) == second)
                       for s in spans), (page.number, label)
        if (width, height) == (595, 842):
            assert abs(page.rect.width - 210*72/25.4) < .0006
            assert abs(page.rect.height - 297*72/25.4) < .0006
        else:
            assert (page.rect.width, page.rect.height) == (width, height)
        words = page.get_text("words")
        assert words
        for x, y, right, bottom, word, *_ in words:
            assert x >= -1 and y >= -1 and right <= width+1 and bottom <= height+1, (page.number, word, x, y, right, bottom)
        if ieee and width >= 595:
            assert not any(top > height - 36 for _, top, *_ in words)
    if not ieee and width >= 595:
        page = doc[next(number for _, title, number in toc if "Inspecting" in title)-1]
        captions = [page.search_for(label)[0] for label in ("Rising side", "Falling side")]
        assert captions[0].x1 < width/2 <= captions[1].x0
        assert abs(captions[0].y0-captions[1].y0) < 1
    if review:
        assert serial > 30 and sides == ({False} if width == 540 else {False, True})
    # Compare actual reference baselines, independent of the column origin.
    for page in doc:
        lines = [line for block in page.get_text("dict", flags=0)["blocks"]
                 for line in block["lines"]]
        for j, line in enumerate(lines[:-1]):
            if line["spans"][0]["text"].startswith(("[1] J.-Y.", "[2] William")):
                offset = lines[j+1]["bbox"][0] - line["bbox"][0]
                assert abs(offset - (20 if width == 280 else 16)) < .1, offset
                break
        else:
            continue
        break
    else:
        raise AssertionError("missing wrapped reference")
    if width == 612:
        assert any(w[0] >= 312 and w[1] > 180 for w in doc[0].get_text("words"))

    # The direct reader must produce the same visible page, including floats and
    # column notes. Out-of-page jumps and whole-document metadata are omitted.
    cli, book = sys.argv[3:5]
    with tempfile.TemporaryDirectory() as tmp:
        extract = Path(tmp) / "page.pdf"
        for i, expected in enumerate(doc):
            subprocess.run([cli, "export", book, extract, "--target", sys.argv[2],
                            "--format", "pdf", "--page", str(i+1)], check=True)
            with fitz.open(extract) as single:
                assert len(single) == 1
                assert not single.metadata["author"] and not single.get_xml_metadata()
                actual = single[0]
                assert actual.get_text() == expected.get_text(), (book, i)
                assert actual.get_pixmap().digest == expected.get_pixmap().digest, (book, i)
                if ieee and actual.search_for("The timestamps"):
                    ref = actual.search_for("write.[1]")[0]
                    assert any(link["from"].intersects(ref) and link.get("page") == 0
                               for link in actual.get_links())


# Styled front matter can follow arbitrary XML, including styled concepts.
if review and not ieee and width == 612:
    script = Path(__file__).resolve().parents[1] / "examples" / "review.js"
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp) / "styled.md"
        book = source.with_suffix(".typs")
        pdf = source.with_suffix(".pdf")
        source.write_text("""@article
@page 612 792 45 2 10
# Test
@author PrivateName
@affiliation PrivateLab

<concepts class="ccs">KeepConcepts</concepts>

<publication class="credit">PrivateName</publication>

<publication class="credit">
PrivateLab [profile](https://github.com/private)
</publication>

## KeepHeading

KeepBody
""", encoding="utf8")
        subprocess.run([cli, "build", source, book], check=True)
        subprocess.run([cli, "export", book, pdf, "--target", "612x792", "--format", "pdf"], check=True)
        with fitz.open(pdf) as named:
            assert "PrivateName" in named[0].get_text()
            assert any(link.get("uri") == "https://github.com/private" for link in named[0].get_links())
        subprocess.run([cli, "build", source, book, "--script", script], check=True)
        subprocess.run([cli, "export", book, pdf, "--target", "612x792", "--format", "pdf"], check=True)
        with fitz.open(pdf) as styled:
            text = " ".join(p.get_text() for p in styled)
            assert all(word in text for word in ("KeepConcepts", "KeepHeading", "KeepBody"))
            assert styled.metadata["author"] == "Anonymous Author(s)"
            surfaces = [text, styled.get_xml_metadata(), styled.metadata, styled.get_toc(),
                        [link for p in styled for link in p.get_links()]]
            assert "private" not in str(surfaces).lower(), surfaces
