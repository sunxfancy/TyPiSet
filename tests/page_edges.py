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

    def build(edges, valid=True, size="420pt 360pt"):
        scss.write_text(
            "@page paper { size:" + size + "; column-count:2; column-gap:0.25in; font-size:10pt; gutter:12pt;"
            + edges + " } h1 {typiset-running-head:title;}"
            "p:nth-of-type(2),p:nth-of-type(4){break-before:column;}"
            "p:nth-of-type(3){break-before:page;}", encoding="utf8")
        result = subprocess.run([cli, "build", md, book, "--style", scss], capture_output=True)
        assert (result.returncode == 0) == valid, (edges, result.stderr)

    def export(name, *args, target="420x360"):
        path = root / name
        subprocess.run([cli, "export", book, path, "--target", target,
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
                assert positions[second][0] == x + (width + 18) // 2, (rule, positions)
                assert positions[str(n+1)] == (x + (width - 4) // 2, 360 - bottom // 2)
                if n:
                    assert positions["Paper"][1] < top
                    assert positions[first][1] == top + 10
                with export("indexed.pdf", "--page", str(n+1)) as indexed:
                    assert indexed[0].get_pixmap().digest == page.get_pixmap().digest
    for invalid in ("margin:20pt 22pt 24pt 26pt 28pt;", "margin-top:10pt;",
                    "margin:10pt -2pt;", "margin:10pt 400pt;", "margin:320pt 12pt 50pt;"):
        build(invalid, False)

    for size, width, height in [
        ("A4", 595, 842), ("210mm 29.7cm", 595, 842),
        ("A4 landscape", 842, 595), ("595pt 842pt", 595, 842),
        ("555.501pt 700.21pt", 556, 700),
        ("letter landscape", 792, 612), ("portrait Letter", 612, 792),
        ("8.5in 11in", 612, 792), ("50pc", 600, 600),
    ]:
        build("margin: .5in 3pc 48px 25.4mm;", size=size)
        with export("units.pdf", target=f"{width}x{height}") as doc:
            assert len(doc)==2
            a4 = (210*72/25.4, 297*72/25.4)
            expected = {"A4": a4, "210mm 29.7cm": a4, "A4 landscape": a4[::-1],
                        "555.501pt 700.21pt": (555.501, 700.21)}.get(size, (width, height))
            for page in doc:
                assert abs(page.rect.width-expected[0]) < .0006, (size, page.rect)
                assert abs(page.rect.height-expected[1]) < .0006, (size, page.rect)
                with export("indexed.pdf", "--page", str(page.number+1),
                            target=f"{width}x{height}") as indexed:
                    assert indexed[0].rect == page.rect
                    assert indexed[0].get_pixmap().digest == page.get_pixmap().digest
            assert doc[0].search_for("Alpha")[0].x0==84
            assert doc[1].search_for("Gamma")[0].x0==72
    for size in ("a4 wide", "100% 22cm", "letter 2in", "10em 20em", "5in 8in 2in"):
        build("margin: 12pt;", False, size)

    # A forced page boundary closes the current column group, even when
    # the page itself also starts with a forced break.
    md.write_text("@article\n# Paper\n" + "\n\n".join(f"Row{i}" for i in range(1, 14)),
                  encoding="utf8")
    scss.write_text("@page paper {size:420pt 360pt; margin:24pt; column-count:2; font-size:10pt;}"
                    "p:nth-of-type(7),p:nth-of-type(13){break-before:page;}", encoding="utf8")
    subprocess.run([cli, "build", md, book, "--style", scss], check=True)
    with export("groups.pdf") as doc:
        assert len(doc) == 3
        for index, page in enumerate(doc):
            words = [(w[4], w[0] > 210) for w in page.get_text("words") if w[4].startswith("Row")]
            expected = [(f"Row{index*6+i}", i > 3) for i in range(1, 7 if index < 2 else 2)]
            assert words == expected, words
            with export("group.pdf", "--page", str(index+1)) as single:
                assert single[0].get_pixmap().digest == page.get_pixmap().digest

    # A short appendix heading must stay with its text after balancing.
    md.write_text("@article\n# Study\n" + "\n\n".join(f"Trial{i}" for i in range(6)) +
                  "\n\n## Appendix {#appendix}\nDetails [@one].\n@ref one Source material.",
                  encoding="utf8")
    examples = Path(__file__).resolve().parents[1] / "examples"
    (root / "_conference.scss").write_bytes((examples / "_conference.scss").read_bytes())
    for venue in ("ieee", "acm"):
        style = examples / (venue + ".scss")
        scss.write_text(style.read_text(encoding="utf8") +
                        "\n#appendix > h2 {break-before:page;}", encoding="utf8")
        subprocess.run([cli, "build", md, book, "--style", scss], check=True)
        with export("appendix.pdf", target="612x792") as doc:
            assert len(doc) == 2
            assert doc[0].search_for("Trial3")[0].x0 > 306
            assert doc[1].search_for("Appendix") and doc[1].search_for("Details")
            assert doc[1].search_for("Source material")

    # An impossible paragraph keep must not push all prose past the title page.
    md.write_text("@article\n# Study\n## Findings\n" + "Evidence " * 380, encoding="utf8")
    for columns in (1, 2):
        results = []
        for rule in ("", "break-inside:avoid;"):
            scss.write_text("@page paper {size:420pt 360pt; margin:24pt; font-size:10pt;"
                            f"column-count:{columns};}} p {{orphans:3;widows:3;{rule}}}",
                            encoding="utf8")
            subprocess.run([cli, "build", md, book, "--style", scss], check=True)
            with export("long.pdf") as doc:
                assert len(doc) > 1
                assert doc[0].search_for("Findings") and doc[0].search_for("Evidence"), rule
                results.append([page.get_pixmap().digest for page in doc])
        assert results[0] == results[1]

    # A paragraph fitting a fresh page still moves as a unit.
    md.write_text("@article\n# Study\n" + "Lead " * 215 + "\n\n" + "Result " * 152,
                  encoding="utf8")
    scss.write_text("@page paper {size:420pt 360pt; margin:24pt; column-count:1; font-size:10pt;}"
                    "p:nth-of-type(2){break-inside:avoid;}", encoding="utf8")
    subprocess.run([cli, "build", md, book, "--style", scss], check=True)
    with export("kept.pdf") as doc:
        assert len(doc) == 2
        assert not doc[0].search_for("Result") and doc[1].search_for("Result")
        assert not doc[1].search_for("Lead")

    # A proof too large for a column may break between paragraphs. Its heading
    # still travels with the opening and explicit page boundaries still win.
    proof = "@article\n# Study\n@proof\n  Opening.\n\n" + "\n\n".join(
        f"  Argument{i}." for i in range(80))
    md.write_text(proof, encoding="utf8")
    for columns in (1, 2):
        copies = []
        for rule in ("auto", "avoid"):
            scss.write_text("@page paper {size:420pt 360pt; margin:24pt; font-size:10pt;"
                            f"column-count:{columns};}} proof {{break-inside:{rule};}}",
                            encoding="utf8")
            subprocess.run([cli, "build", md, book, "--style", scss], check=True)
            with export("proof.pdf") as doc:
                assert doc[0].search_for("Proof") and doc[0].search_for("Opening"), rule
                assert doc[-1].search_for("Argument79")
                copies.append([p.get_pixmap().digest for p in doc])
        assert copies[0] == copies[1]

    # Deferral may fill a gap only when the text is free to pass the table.
    for lead in (5, 7):
        md.write_text("@import tables\n@article\n# Study\n" + "Lead.\n\n" * lead +
                      "@table #t Counts\n  Name|Rank\n  Alpha|1\n  Beta|2\n  Omega|3\n\nFollowing.",
                      encoding="utf8")
        for policy in ("auto", "avoid"):
            scss.write_text("@page narrow {size:300pt 260pt; margin:20pt; column-count:1;"
                            "font-size:10pt;} @page wide {size:600pt 260pt; margin:20pt;"
                            "column-count:2; font-size:10pt;} table {float:auto; break-after:"
                            + policy + ";}",
                            encoding="utf8")
            subprocess.run([cli, "build", md, book, "--style", scss], check=True)
            with export("defer.pdf", target="300x260") as doc:
                assert len(doc) == 2
                table_page = int(lead == 7 or policy == "avoid")
                next_page = int(lead == 5 or policy == "avoid")
                assert doc[table_page].search_for("Omega")
                assert doc[next_page].search_for("Following")
                if policy == "avoid":
                    assert doc[1].search_for("Omega")[0].y1 < doc[1].search_for("Following")[0].y0
                with export("deferred.pdf", "--page", "2", target="300x260") as single:
                    assert single[0].get_pixmap().digest == doc[1].get_pixmap().digest
            if lead == 5:
                with export("columns.pdf", target="600x260") as doc:
                    assert len(doc) == 1
                    assert doc[0].search_for("Omega")[0].x0 > 300
                    assert (doc[0].search_for("Following")[0].x0 > 300) == (policy == "avoid")

    # A footer under the first columns must not consume the empty space
    # between the body and the note when a spanning block follows.
    md.write_text("@article\n# Study\nOpening[^n].\n\nWide material.\n\nClosing.\n\n"
                  "[^n]: Footer detail.", encoding="utf8")
    scss.write_text("@page paper {size:420pt 360pt; margin:24pt; column-count:2; font-size:10pt;}"
                    "p:nth-of-type(2){column-span:all;}", encoding="utf8")
    subprocess.run([cli, "build", md, book, "--style", scss], check=True)
    with export("span-note.pdf") as doc:
        assert len(doc) == 1, len(doc)
        page = doc[0]
        boxes = [page.search_for(word)[0] for word in ("Opening", "Wide", "Closing", "Footer")]
        assert all(a.y1 < b.y0 for a, b in zip(boxes, boxes[1:])), boxes
        assert boxes[-1].y0 > 300
        with export("indexed.pdf", "--page", "1") as single:
            assert single[0].get_pixmap().digest == page.get_pixmap().digest

    # Each width change contributes a footer band in citation order.
    md.write_text("@article\n# Study\nOpening[^n].\n\nWide material[^w].\n\nClosing[^m].\n\n"
                  "[^n]: First footer.\n[^w]: Wide footer.\n[^m]: Second footer.", encoding="utf8")
    for forced in (False, True):
        if forced:
            scss.write_text(scss.read_text(encoding="utf8") +
                            "p:nth-of-type(3){break-before:page;}", encoding="utf8")
        subprocess.run([cli, "build", md, book, "--style", scss], check=True)
        with export("footers.pdf") as doc:
            assert len(doc) == 1 + int(forced)
            first, last = doc[0], doc[-1]
            a = first.search_for("First footer")[0]
            b = first.search_for("Wide footer")[0]
            c = last.search_for("Second footer")[0]
            assert a.y1 < b.y0
            assert last.search_for("Closing")[0].y1 < (c if forced else a).y0
            if forced:
                assert b.y0 == c.y0
            else:
                assert b.y1 < c.y0
            for index, page in enumerate(doc):
                links = [link for link in page.get_links() if link["kind"] == fitz.LINK_GOTO]
                assert len(links) == (6 if not forced else (4 if index == 0 else 2)), links
                assert all(link["page"] == index for link in links)
                for call, note in (("Opening", "First footer"), ("Wide material", "Wide footer"),
                                   ("Closing", "Second footer")):
                    if not page.search_for(call):
                        continue
                    source, target = page.search_for(call)[0], page.search_for(note)[0]
                    for origin, destination in ((source, target), (target, source)):
                        hit, = [link for link in links if abs(link["from"].y0 - origin.y0) < 4]
                        assert abs(hit["to"].y - destination.y0) < 4
                with export("indexed.pdf", "--page", str(index+1)) as single:
                    assert single[0].get_pixmap().digest == page.get_pixmap().digest
                    assert len(single[0].get_links()) == len(links)
