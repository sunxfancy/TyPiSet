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


def destination_y(box):
    # XYZ destinations sit two points above the em, links start at 0.8 em ascent.
    return max(0, box.y0 - box.height * 0.2 - 2)


def locations(doc, numeric=True):
    result = []
    first = {}
    returned = set()
    for page in doc:
        for link in page.get_links():
            if link["kind"] != fitz.LINK_GOTO:
                continue
            dest = link["page"], round(link["to"].y, 2)
            box = link["from"]
            # A return annotation covers the numeric marker at an already
            # visited destination, even when it is in the opposite column.
            origin = next((key for key, (_, _, x) in first.items()
                           if key[0] == page.number and abs(key[1] - destination_y(box)) < 0.1
                           and abs(x - box.x0) < 4), None)
            if not numeric:
                # The publication year can appear on a continuation line.
                origin = next((key for key, (n, call, _) in first.items()
                               if n == dest[0] and abs(destination_y(call) - dest[1]) < 0.1
                               and abs(call.x0 - link["to"].x) < 4), None)
            if origin is not None:
                n, call, _ = first[origin]
                assert dest[0] == n and abs(dest[1] - destination_y(call)) < 0.1, link
                assert abs(link["to"].x - call.x0) < 4
                assert origin not in returned
                returned.add(origin)
                continue
            first.setdefault(dest, (page.number, box, link["to"].x))
            if not result or result[-1] != dest:
                result.append(dest)
    assert returned == set(first), (returned, first)
    return result


with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    for style, compact in (("numeric", False), ("numeric", True), ("numeric", "grouped"), ("author-year", True)):
        css = root / "ranges.scss"
        grouped = compact == "grouped"
        mode = "grouped" if grouped else "compact" if compact else "none"
        css.write_text(f"p {{ typiset-citation-ranges: {mode}; }}", encoding="utf8")
        compressed = compact is True and style == "numeric"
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
                assert ("[1, 2, 3]" if grouped else "[1]-[3]" if compressed else "[1], [2], [3]" if style == "numeric" else
                        "(Hopper, 1952; Knuth, 1984; Knuth, 1997)") in text, text
                assert ("[2, pp. 97-99]" if style == "numeric" else
                        "Knuth, 1984, pp. 97-99") in text, text
                locator_hits = [(page, rect) for page in doc for rect in page.search_for("97-99")]
                assert len(locator_hits) == 1, locator_hits
                page, rect = locator_hits[0]
                targets = locations(doc, style == "numeric")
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

    # The middle item is never displayed as a citation. Its bibliography
    # marker must not send the reader to either endpoint of the range.
    css.write_text("p { typiset-citation-ranges: compact; }", encoding="utf8")
    md.write_text("@article\n@page 595 842 50 1 10\n# Range\n"
                  "See [@hopper1952; @knuth1984; @knuth1997].", encoding="utf8")
    subprocess.run([cli, "build", md, book, "--style", css, "--bib", samples / "references.bib"], check=True)
    size = "595x842"
    with export("range.pdf") as doc:
        assert len(locations(doc)) == 2
        page = doc[0]
        middle, = page.search_for("[2]")
        assert not any(link["from"].intersects(middle) for link in page.get_links())

    # The title, locator and DOI deliberately repeat the publication year.
    # Only the formatter's year field, including its suffix, returns to prose.
    bib = root / "collision.bib"
    bib.write_text("""@article{a,author={Lee, Ada},year=2024,title={Trial 2024},
      journal={Reports},volume=2,doi={10.1234/2024}}
    @article{b,author={Lee, Ada},year=2024,title={Second 2024},
      journal={Reports},volume=3}""", encoding="utf8")
    md.write_text("@article\n@cite-style author-year\n@page 595 842 50 1 10\n"
                  "# Results\nSee [@a, p. 2024].\n\nCompare [@b].\n\nAgain [@a].",
                  encoding="utf8")
    for venue in ("ieee", "acm"):
        css.write_text("reference {typiset-bib-style:" + venue + ";}", encoding="utf8")
        subprocess.run([cli, "build", md, book, "--style", css, "--bib", bib], check=True)
        with export("years.pdf") as doc:
            page = doc[0]
            links = page.get_links()
            assert any(link.get("uri") == "https://doi.org/10.1234/2024" for link in links)
            boundary = page.search_for("References")[0].y0
            returns = [link for link in links if link["kind"] == fitz.LINK_GOTO
                       and link["from"].y0 > boundary]
            assert len(returns) == 2, returns
            for year in ("2024a", "2024b"):
                matches = page.search_for(year)
                marker = next(r for r in matches if r.y0 > boundary)
                call = matches[0]
                hit, = [r for r in returns if r["from"].contains((marker.tl + marker.br) / 2)]
                assert abs(hit["to"].y - call.y0) < 5
                assert abs(hit["from"].width - marker.width) < 3

    # A source first cited in a table gets the same label in subsequent prose.
    for style in ("numeric", "author-year"):
        md.write_text("""@import tables
@article
@cite-style """ + style + """
@page 612 792 45 1 10
# Methods

| Topic | Source |
| --- | ---: |
| A\\|B | [@knuth1984, p. 97] |
| Compared | [@hopper1952; @knuth1984] [code](https://github.com/elite-lang/Lex) |

@table #methods Reading list
  Topic | Source
  Sorting | [@knuth1997]

Repeat [@knuth1984].
""", encoding="utf8")
        subprocess.run([cli, "build", md, book, "--bib", samples / "references.bib"], check=True)
        size = "612x792"
        with export("methods.pdf") as doc:
            page = doc[0]
            text = " ".join(page.get_text().split())
            assert "A|B" in text and "[@" not in text, text
            assert ("[1, p. 97]" if style == "numeric" else "Knuth, 1984, p. 97") in text, text
            assert ("[2], [1]" if style == "numeric" else "Hopper, 1952; Knuth, 1984") in text, text
            assert ("Sorting [3]" if style == "numeric" else "Sorting (Knuth, 1997)") in text, text
            repo, = [l for l in page.get_links() if l.get("uri") == "https://github.com/elite-lang/Lex"]
            label, = page.search_for("code")
            assert repo["from"].contains((label.tl + label.br) / 2)
            calls = [l for l in page.get_links() if l["kind"] == fitz.LINK_GOTO
                     and l["from"].y0 < page.search_for("References")[0].y0]
            assert len(calls) == 5, calls
            targets = [round(l["to"].y) for l in calls]
            assert len(set(targets)) == 3 and targets[0] == targets[2] == targets[4]
            returns = [l for l in page.get_links() if l["kind"] == fitz.LINK_GOTO
                       and l["from"].y0 > page.search_for("References")[0].y0]
            assert len(returns) == 3, returns
            for i in (0, 1, 3):
                box = calls[i]["from"]
                assert any(abs(link["to"].x + 2 - box.x0) < 1.01 and
                           abs(link["to"].y - destination_y(box)) < 1 for link in returns), (i, box, returns)

    # Inline destinations belong to the caption, never to the image path.
    (root / "plot[raw](1).png").write_bytes((samples / "profile.png").read_bytes())
    for style in ("numeric", "author-year"):
        md.write_text(r"""@article
@cite-style """ + style + r"""
@page 280 540 18 1 10
# Captions

$$x=1\label{limit}$$

![Plot of \eqref{limit}. Use $[0,1)$ or \([a,b)\). See [source](https://github.com/elite-lang/Lex) and [@knuth1984].](plot[raw](1).png) {#trace}

See [#trace].
""", encoding="utf8")
        subprocess.run([cli, "build", md, book, "--bib", samples / "references.bib"], check=True)
        size = "280x540"
        with export("caption.pdf") as doc:
            page = doc[0]
            assert len(page.get_image_info()) == 1
            text = " ".join(page.get_text().split())
            assert "Figure 1. Plot of (1)." in text and "See Figure 1." in text, text
            links = page.get_links()
            for label, uri in (("source", "https://github.com/elite-lang/Lex"),
                               ("[1]" if style == "numeric" else "Knuth,", None)):
                mark = page.search_for(label)[0]
                hit, = [l for l in links if l["from"].contains((mark.tl + mark.br) / 2)]
                assert hit.get("uri") == uri
                if not uri:
                    assert hit["to"].y > mark.y1
            assert sum(l["kind"] == fitz.LINK_GOTO for l in links) >= 4, links

    # A math closing bracket must not terminate the surrounding caption.
    md.write_text(r"""@article
@page 280 540 18 1 10
# Intervals

![Use $(0,1]$ and $\sqrt[3]{x}$ here.](plot[raw](1).png)
""", encoding="utf8")
    subprocess.run([cli, "build", md, book], check=True)
    with export("interval.pdf") as doc:
        page = doc[0]
        assert len(page.get_image_info()) == 1
        assert page.search_for("here.") and page.get_drawings()
    md.write_text(r"![Use $(0,1]$ (plot[raw](1).png)", encoding="utf8")
    bad = subprocess.run([cli, "build", md, book], capture_output=True)
    assert bad.returncode != 0 and b"expected ![caption](path)" in bad.stderr, bad.stderr

    # Compare macro expansion with the literal reference in both venue styles.
    md.write_text("@article\n# Strings\nSee [@knuth1984].\n", encoding="utf8")
    bib = md.with_suffix(".bib")
    literal = (samples / "references.bib").read_text(encoding="utf8")
    expanded = ('@string{Jan = "Jan."}\n' + '@string(pub = "The " # {Computer},)\n@STRING{J = PUB # " Journal"}\n'
                + literal.replace("{The Computer Journal}", "j")
                .replace("year = 1984", 'month = JAN, year = 19 # "84"'))
    for venue in ("ieee", "acm"):
        copies = []
        for data in (literal, expanded):
            bib.write_text(data, encoding="utf8")
            subprocess.run([cli, "build", md, book, "--style", samples / (venue + ".scss"),
                            "--bib", bib], check=True)
            with export("strings.pdf") as doc:
                copies.append(" ".join(" ".join(p.get_text() for p in doc).split()))
        assert copies[0] == copies[1] and "Computer Journal" in copies[1], copies
    for prefix, error in [("@string{x=x}", "Undefined string"),
                          ("@string{x=1} @string{X=2}", "Duplicate string"),
                          ('@string{jan="Jan."} @string{JAN="January"}', "Duplicate string"),
                          ("@string{x=1 #}", "Expected string name"),
                          ("@string{x0=1}" + "".join(
                              f"@string{{x{i}=x{i-1} # x{i-1}}}" for i in range(1, 26)),
                           "Expanded bibliography too large")]:
        bib.write_text(prefix + "\n" + literal, encoding="utf8")
        bad = subprocess.run([cli, "build", md, book, "--bib", bib], capture_output=True)
        assert bad.returncode and error.encode() in bad.stderr, bad.stderr

    md.write_text("@article\n# Proceedings\nSee [@one; @two].\n", encoding="utf8")
    parent = """@proceedings{meeting, title={Annual Forum}, year=2023,
      publisher={Sample Press}, doi={10.1234/parent}, pages={1--999}}"""
    papers = """@inproceedings{one, author={Doe, Jane}, title={First}, pages={5--7}, crossref={meeting}}
    @inproceedings{two, author={Lee, Tao}, title={Second}, year=2024,
      booktitle={Workshop}, crossref={meeting}}"""
    direct = papers.replace("crossref={meeting}", "publisher={Sample Press}")
    direct = direct.replace("pages=", "year=2023, booktitle={Annual Forum}, pages=")
    for venue in ("ieee", "acm"):
        copies = []
        for data in (direct, parent + papers, papers + parent):
            bib.write_text(data, encoding="utf8")
            subprocess.run([cli, "build", md, book, "--style", samples / (venue + ".scss"),
                            "--bib", bib], check=True)
            with export("shared.pdf") as doc:
                copies.append(" ".join(" ".join(p.get_text() for p in doc).split()))
        assert len(set(copies)) == 1 and "Annual Forum" in copies[0] and "2024" in copies[0], copies
    for data in (papers, papers.replace("{meeting}", "{two}"),
                 parent.replace("year=2023", "crossref={meeting}") + papers):
        bib.write_text(data, encoding="utf8")
        bad = subprocess.run([cli, "build", md, book, "--bib", bib], capture_output=True)
        assert bad.returncode and b"BibTeX line" in bad.stderr, bad.stderr

    for venue, labels in (("ieee", ("Ph.D. dissertation", "Master's thesis")),
                          ("acm", ("Ph.D. Dissertation", "Master's Thesis"))):
        subprocess.run([cli, "build", samples / "theses.md", book,
                        "--style", samples / (venue + ".scss"),
                        "--bib", samples / "theses.bib"], check=True)
        for size in ("612x792", "280x540"):
            with export("theses.pdf") as doc:
                text = " ".join(" ".join(p.get_text() for p in doc).split())
                for phrase in (*labels, "M.A. thesis", "North College, Boston",
                               "West College", "Hill College, York", "2024"):
                    assert phrase in text, text
    bib.write_text("@phdthesis{one, author={Lee}, title={Test}, year=2020}", encoding="utf8")
    bad = subprocess.run([cli, "build", md, book, "--bib", bib], capture_output=True)
    assert bad.returncode and b"Missing school or institution in one" in bad.stderr, bad.stderr

    for venue, labels in (("ieee", ("J. Doe and L. Hill, Eds.", "S. Fox, Ed.", "ch. 2")),
                          ("acm", ("Jane Doe and Lee Hill, Eds.", "Sam Fox, Ed.", "Chapter 2"))):
        subprocess.run([cli, "build", samples / "chapters.md", book,
                        "--style", samples / (venue + ".scss"),
                        "--bib", samples / "chapters.bib"], check=True)
        for size in ("612x792", "280x540"):
            with export("chapters.pdf") as doc:
                text = " ".join(" ".join(p.get_text() for p in doc).split())
                for phrase in (*labels, "15-29", "31-40", "2nd ed."):
                    assert phrase in text, text
                assert text.count("Type Handbook") == text.count("North Press") == 3, text
    bib.write_text("@incollection{one, author={Lee}, title={Test}, year=2020}", encoding="utf8")
    bad = subprocess.run([cli, "build", md, book, "--bib", bib], capture_output=True)
    assert bad.returncode and b"Missing booktitle in one" in bad.stderr, bad.stderr
