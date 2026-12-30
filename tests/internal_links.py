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

    def export(size, name, *args):
        path = root / name
        subprocess.run([cli, "export", book, path, "--target", size,
                        "--format", "pdf", *args], check=True)
        return fitz.open(path)

    for size in ("280x540", "612x792"):
        with export(size, "full.pdf") as full:
            assert len(full) == 2
            for i, (local, remote, target) in enumerate([
                    ("local setup", "later findings", "Results"),
                    ("this section", "study design", "Design")]):
                links = destinations(full[i])
                assert set(links) == {local, remote}, links
                assert links[local][0] == i and links[remote][0] == 1 - i
                heading = full[1-i].search_for(target)[0]
                assert abs(links[remote][1].y - heading.y0) < 6
                with export(size, "page.pdf", "--page", str(i + 1)) as single:
                    assert destinations(single[0]) == {local: (0, links[local][1])}
                    assert single[0].get_pixmap().digest == full[i].get_pixmap().digest

    # A later use on another page must not overwrite the first return address.
    source.write_text("""@article
@page 280 540 18 1 11
@page 612 792 45 2 10
# Notes

## Design

First use[^data] and again[^data].

## Results {#results}

Repeated[^data].

[^data]: Available [online](https://github.com/elite-lang/Lex).
""", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    for size in ("280x540", "612x792"):
        with export(size, "notes.pdf") as full:
            first = full[0]
            calls = first.search_for("[1]")
            assert len(calls) == 3, calls
            areas = first.get_links()
            assert len(areas) == 4, areas
            for i, rect in enumerate(calls):
                hit = [link for link in areas if link["from"].contains((rect.tl + rect.br) / 2)]
                assert len(hit) == 1 and hit[0]["page"] == 0, hit
                dest = hit[0]["to"]
                expected = calls[0 if i == 2 else 2]
                assert abs(dest.x - expected.x0) < 4 and abs(dest.y - expected.y0) < 5
            assert any(link.get("uri", "").endswith("/Lex") for link in areas)
            assert full[1].get_links()[0]["page"] == 0
            with export(size, "opening.pdf", "--page", "1") as single:
                assert len(single[0].get_links()) == 4
            with export(size, "later.pdf", "--page", "2") as single:
                assert not single[0].get_links()

    source.write_text("""@article
@page 280 540 18 1 10
# Study

## Target {#anchor}

[Alpha](#anchor)[Beta](#anchor)

[Gamma](#anchor)[Delta](#anchor)
""", encoding="utf8")
    style.write_text("p {font-size:10pt;line-height:11pt;margin-top:0;margin-bottom:0;}", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    with export("280x540", "tight.pdf") as full:
        page = full[0]
        assert set(destinations(page)) == {"Alpha", "Beta", "Gamma", "Delta"}
        boxes = [link["from"] for link in page.get_links()]
        for i, box in enumerate(boxes):
            assert all(not box.intersects(other) for other in boxes[:i]), boxes

    source.write_text(r"""@article
@page 280 540 18 1 10
# Study

## Method {#eqref:1}

Compare \eqref{energy} with \eqref{mass}. Repeat \eqref{energy}.

$$m=1\label{mass}$$

## Results {#results}

$$E=mc^2\label{energy}$$

See \eqref{mass}.
""", encoding="utf8")
    style.write_text("section#results > h2 {break-before:page;}", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    with export("280x540", "equations.pdf") as full:
        assert len(full) == 2
        for n, expected in enumerate(([1, 0, 1], [0])):
            page = full[n]
            links = page.get_links()
            assert [link["page"] for link in links] == expected, links
            for link in links:
                target = link["page"]
                label = f"({target + 1})"
                assert any(link["from"].contains((r.tl + r.br) / 2) for r in page.search_for(label))
                numbers = full[target].search_for(label)
                assert any(r.x0 > 220 and 0 <= r.y0 - link["to"].y < 24
                           for r in numbers), (numbers, link)
            with export("280x540", "equation-page.pdf", "--page", str(n + 1)) as one:
                assert len(one[0].get_links()) == expected.count(n)
                assert one[0].get_pixmap().digest == page.get_pixmap().digest

    # Both table renderers translate row-relative link offsets before wrapping.
    source.write_text(r"""@import tables
@article
@page 280 540 18 1 10
# Study

$$m=1\label{mass}$$

| Term \eqref{mass} | Reference |
| :--- | ---: |
| A\|B \eqref{energy} |  \eqref{mass}  |
| A long wrapped description ending in \eqref{mass} | \eqref{energy} |

@table #values Measurements
  Term | Reference
  Test | \eqref{energy}

## Results {#results}

$$E=mc^2\label{energy}$$
""", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    with export("280x540", "table-links.pdf") as full:
        page = full[0]
        assert "A|B" in page.get_text()
        links = page.get_links()
        assert len(links) == 6, links
        for target in (0, 1):
            hits = [link["from"] for link in links if link["page"] == target]
            assert len(hits) == 3
            markers = page.search_for(f"({target + 1})")
            for hit in hits:
                assert sum(hit.contains((r.tl + r.br) / 2) for r in markers) == 1, (hit, markers)
        with export("280x540", "cells.pdf", "--page", "1") as one:
            assert len(one[0].get_links()) == 3
            assert one[0].get_pixmap().digest == page.get_pixmap().digest

    source.write_text(r"""@article
@page 280 360 18 1 10
# Study

$$m=1\label{mass}$$

| Model | Source \eqref{mass} |
| --- | ---: |
""" + "".join(f"| M{i} | sample |\n" for i in range(48)), encoding="utf8")
    subprocess.run([cli, "build", source, book], check=True)
    with export("280x360", "repeat.pdf") as full:
        assert len(full) >= 3
        for page in full:
            link, = page.get_links()
            assert link["page"] == 0
            assert any(link["from"].contains((r.tl + r.br) / 2) for r in page.search_for("(1)"))

    # Inline links in both table syntaxes work independently of citations.
    source.write_text(r"""@import tables
@article
@page 280 540 18 1 10
# Study

## Design {#plan}

| Repository | Section |
| --- | ---: |
| A\|B [source](https://github.com/elite-lang/Lex) | [§results] |
| [method](#plan) | [findings](#results) |

@table #summary Index
  Code | Section
  [scanner](https://github.com/elite-lang/LR_Scanner) | [discussion](#results)

## Results {#results}

See [#summary].
""", encoding="utf8")
    style.write_text("section#results > h2 {break-before:page;}", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    with export("280x540", "resources.pdf") as full:
        page = full[0]
        links = page.get_links()
        assert len(links) == 6, links
        for text, target in (("source", "https://github.com/elite-lang/Lex"),
                             ("scanner", "https://github.com/elite-lang/LR_Scanner"),
                             ("method", 0), ("findings", 1), ("discussion", 1)):
            rect, = page.search_for(text)
            hit, = [l for l in links if l["from"].contains((rect.tl + rect.br) / 2)]
            assert hit.get("uri", hit.get("page")) == target, hit
        assert len([l for l in links if l.get("page") == 1]) == 3
        assert full[1].get_links()[0]["page"] == 0
        with export("280x540", "resources-first.pdf", "--page", "1") as one:
            assert len(one[0].get_links()) == 3
            assert one[0].get_pixmap().digest == page.get_pixmap().digest

    mixed = Path(__file__).resolve().parents[1] / "examples" / "mixed-equations.md"
    source.write_text(mixed.read_text(encoding="utf8").replace(
        "@article", "@article\n@page 280 540 18 1 10"), encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    with export("280x540", "mixed.pdf") as full:
        assert len(full) == 2
        for i, page in enumerate(full):
            numbers = [w[4] for w in page.get_text("words") if w[0] > 230 and w[4].startswith("(")]
            assert numbers == [f"({n})" for n in range(1 + i*3, 4 + i*3)], numbers
        text = " ".join(full[0].get_text().split())
        assert "Equation 2 and Equation 3" in text and "in (4)." in text, text
        assert [l["page"] for l in full[0].get_links()] == [0, 0, 0, 1]
        assert [l["page"] for l in full[1].get_links()] == [1, 0, 1, 1]

        # The long and short forms must land on exactly the same row.
        assert "into (3)" in " ".join(full[1].get_text().split())
        assert full[0].get_links()[2]["to"] == full[1].get_links()[1]["to"]
        for i, sequence in enumerate(((1, 2, 3, 4), (5, 3, 4, 6))):
            for link, number in zip(full[i].get_links(), sequence):
                page = full[link["page"]]
                marker, = [w for w in page.get_text("words")
                           if w[0] > 230 and w[4] == f"({number})"]
                assert 0 <= marker[1] - link["to"].y < 12, (number, marker, link)

    for body in (r"$$y=2\label{row}$$" + "\n\n@align\n  #row x=1",
                 "@align\n  #row x=1\n\n" + r"$$y=2\label{row}$$"):
        source.write_text("@import align\n@article\n# Test\n" + body, encoding="utf8")
        result = subprocess.run([cli, "build", source, book], capture_output=True)
        assert result.returncode != 0 and b"duplicate equation label: row" in result.stderr

    spaced = mixed.read_text(encoding="utf8").replace(
        "@article", "@article\n@page 280 540 18 1 10").replace(
        r"\label{initial}", "\\label\n { initial }").replace(
        r"\label{delta}", "\\label\t{ delta }").replace(
        r"\eqref{position}", r"\eqref  { position }").replace(
        r"\eqref{delta}", r"\eqref {delta}")
    source.write_text(spaced, encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    with export("280x540", "spaced.pdf") as actual, fitz.open(root / "mixed.pdf") as expected:
        assert len(actual) == len(expected)
        for a, e in zip(actual, expected):
            assert a.get_pixmap().digest == e.get_pixmap().digest
            assert a.get_links() == e.get_links()
    for command in (r"\label { }", r"\label {a b}", r"\label {x} \label{y}", r"\label {x"):
        source.write_text("$$x" + command + "$$", encoding="utf8")
        result = subprocess.run([cli, "build", source, book], capture_output=True)
        assert result.returncode != 0 and b"equation label" in result.stderr, result.stderr

    # Ignore commented labels and delimiters before counting the aligned rows.
    clean = mixed.read_text(encoding="utf8").replace(
        "@article", "@article\n@page 280 540 18 1 10").replace(
        "$$v(0)=v_0$$", r"$$p=50\%$$")
    annotated = clean.replace("x(0)=x_0", r"x(0)=x_0 % \label{fake} $$").replace(
        r"\label{initial}", "% removed line\n\\label{initial} % note").replace(
        r"$$p=50\%$$", r"$$p=50\%$$ % \label{ignored}").replace(
        r"\[s(t)", "\\[ % \\]\ns(t)")
    for name, body in (("clean", clean), ("comments", annotated)):
        source.write_text(body, encoding="utf8")
        subprocess.run([cli, "build", source, book, "--style", style], check=True)
        with export("280x540", name + ".pdf") as doc:
            rendered = [(p.get_pixmap().digest, p.get_links()) for p in doc]
            if name == "clean":
                baseline = rendered
            else:
                assert rendered == baseline

    script = root / "display.js"
    script.write_text(r"""
const m = typiset.math;
if (m.stripComment("50\\% % comment") !== "50\\% " ||
    m.stripComment("x\\\\% tail") !== "x\\\\") throw Error("escape parity");
markdown + m.display("p=50\\% % estimated", {label:"rate"});
""", encoding="utf8")
    source.write_text("@article\n@page 280 540 18 1 10\n# Rate\nSee \\eqref{rate}.", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--script", script], check=True)
    with export("280x540", "rate.pdf") as doc:
        assert doc[0].search_for("See (1)") and len(doc[0].get_links()) == 1

    bounds = mixed.with_name("aligned-bounds.md").read_text(encoding="utf8").replace(
        "@article", "@article\n@page 280 540 18 1 10")
    explicit = bounds.replace(r" \leq ", r" &\leq ").replace(" M > 0", " M &> 0")
    for name, body in (("automatic", bounds), ("explicit", explicit)):
        source.write_text(body, encoding="utf8")
        subprocess.run([cli, "build", source, book], check=True)
        with export("280x540", name + ".pdf") as doc:
            rendered = [(p.get_pixmap().digest, p.get_links()) for p in doc]
            if name == "automatic":
                baseline = rendered
                assert any(p.search_for("(6)") for p in doc)
            else:
                assert rendered == baseline
    script.write_text(r"""
const split = typiset.math.splitAligned;
for (const [expr, left] of [
  ["a \\approx b", "a"], ["a \\geq b", "a"], ["a \\in S", "a"],
  ["a \\leq b &< c", "a \\leq b"], ["\\left(x=y\\right) > z", "\\left(x=y\\right)"],
  ["\\sum_{i=1}^n i = s", "\\sum_{i=1}^n i"],
  ["\\begin{matrix}a&b\\end{matrix} = v", "\\begin{matrix}a&b\\end{matrix}"],
  ["\\infty = y", "\\infty"]]) {
  if (split(expr).left !== left) throw Error("bad split: " + expr);
}
markdown;
""", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--script", script], check=True)
    for row in ("% nothing here", r"a \leq", "a & = & b", r"\begin{matrix}a\end{cases} = b"):
        source.write_text("@import align\n@align #test Title\n  " + row, encoding="utf8")
        assert subprocess.run([cli, "build", source, book], capture_output=True).returncode != 0

    selected = mixed.with_name("selected-equations.md").read_text(encoding="utf8")
    source.write_text(selected.replace("@article", "@article\n@page 280 540 18 1 10"), encoding="utf8")
    subprocess.run([cli, "build", source, book], check=True)
    with export("280x540", "selected.pdf") as doc:
        numbers = [w for p in doc for w in p.get_text("words") if w[0] > 230 and w[4].startswith("(")]
        assert [w[4] for w in numbers] == ["(1)", "(2)"], numbers
        links = [link for p in doc for link in p.get_links()]
        assert len(links) == 3 and links[0]["to"] == links[1]["to"], links
        for link, mark in zip(links, (numbers[0], numbers[0], numbers[1])):
            assert 0 <= mark[1] - link["to"].y < 12
        for i, page in enumerate(doc):
            with export("280x540", "selected-page.pdf", "--page", str(i + 1)) as single:
                assert page.get_pixmap().digest == single[0].get_pixmap().digest
    source.write_text("@import align\n@article\n@page 280 540 18 1 10\n# Mid\n\n@align\n  x = 1 \\nonumber + y", encoding="utf8")
    subprocess.run([cli, "build", source, book], check=True)
    with export("280x540", "mid-nonumber.pdf") as doc:
        text = " ".join(page.get_text() for page in doc)
        assert "1" in text and "(1)" not in text, text
    for row in (r"#bad a = b \notag",):
        source.write_text("@import align\n@align\n  " + row, encoding="utf8")
        assert subprocess.run([cli, "build", source, book], capture_output=True).returncode != 0

    derivation = mixed.with_name("continuation.md").read_text(encoding="utf8")
    for name, body in (("suffix", derivation), ("prefix", derivation.replace(
            r"&\leq E[X^2] \label{bound}", r"#bound &\leq E[X^2]"))):
        source.write_text(body, encoding="utf8")
        subprocess.run([cli, "build", source, book], check=True)
        with export("280x540", name + ".pdf") as doc:
            pages = [(p.get_pixmap().digest, p.get_links()) for p in doc]
            assert sum(len(links) for _, links in pages) == 2
            if name == "suffix":
                baseline = pages
            else:
                assert body != derivation and pages == baseline
    for row in (r"#a x=y \label{b}", r"x=y \label{}", r"x=y \label{a b}",
                r"x=y \label{a}\label{b}", r"x=y \notag \label{a}", r"x={y\label{a}}"):
        source.write_text("@import align\n@align\n  " + row, encoding="utf8")
        assert subprocess.run([cli, "build", source, book], capture_output=True).returncode != 0

    for before in (True, False):
        display = "$$\nx=1\n\\label\n {first}\n$$\n\n"
        system = "@align\n  #second y=x+1\n\n"
        source.write_text("@import align\n@article\n@page 280 540 18 1 10\n# Order\n"
                          "See [#first], [result](#first) and \\eqref{first}.\n\n"
                          + (display + system if before else system + display), encoding="utf8")
        subprocess.run([cli, "build", source, book], check=True)
        with export("280x540", "order.pdf") as doc:
            targets = destinations(doc[0])
            number = 1 if before else 2
            assert targets[f"Equation {number}"] == targets["result"] == targets[f"({number})"], targets
            assert len(doc[0].search_for(f"({number})")) == 2
            with export("280x540", "order-page.pdf", "--page", "1") as one:
                assert destinations(one[0]) == targets

    listing = mixed.with_name("listing-lines.md").read_text(encoding="utf8")
    listing = listing.replace("@article", "@article\n@page 280 540 18 1 10\n@page 612 792 45 2 10")
    source.write_text(listing, encoding="utf8")
    subprocess.run([cli, "build", source, book], check=True)
    for target in ("280x540", "612x792"):
        with export(target, "listing.pdf") as doc:
            links = [link for page in doc for link in page.get_links()]
            assert len(links) == 3
            for mark, link in zip(("103  ", "104  ", "Incremental average"), links):
                page = doc[link["page"]]
                assert any(abs(box.y0 - link["to"].y) < 12 for box in page.search_for(mark)), mark
            text = "".join(page.get_text() for page in doc)
            assert "#include" not in text and "count;" in text and "lines=" not in text
            for i, page in enumerate(doc):
                with export(target, "listing-page.pdf", "--page", str(i + 1)) as one:
                    assert page.get_pixmap().digest == one[0].get_pixmap().digest
    for option in ("lines=0", "lines=4-2", "lines=2-7", "start=0", "start=3-4",
                   "highlight=0", "highlight=4", "highlight=1,2-3,3", "highlight=3-1",
                   "highlight=1 highlight=2", "highlight=1,", "lines=2-3 highlight=1",
                   "lines=2 lines=3", "lines=1-3", "lines=2-6 start=1010"):
        if option in ("lines=1-3", "lines=2-6 start=1010"):
            invalid = listing.replace("lines=2-6 start=100 highlight=103", option)
        else:
            invalid = f"@import listings\n:::code [{option}] Test\none\ntwo\nthree\n:::"
        source.write_text(invalid, encoding="utf8")
        assert subprocess.run([cli, "build", source, book], capture_output=True).returncode != 0

    # Select displayed numbers, including a long line split over multiple fragments.
    listing = listing.replace("highlight=103", "highlight=105,102-103").replace(
        "@page 280 540", "@page 180 540")
    source.write_text(listing, encoding="utf8")
    style = root / "highlight.scss"
    style.write_text("code.highlight { color: #174b88; }", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    with export("180x540", "highlight.pdf") as doc:
        colored = []
        for i, page in enumerate(doc):
            with export("180x540", "highlight-page.pdf", "--page", str(i + 1)) as one:
                assert page.get_pixmap().digest == one[0].get_pixmap().digest
            colored.extend(span["text"] for block in page.get_text("dict")["blocks"]
                           for line in block["lines"] for span in line["spans"]
                           if span["color"] == 0x174B88)
        assert len(colored) > 3
        assert "".join("".join(colored).split()) == (
            "102//countincludesthenewobservation.103mean+=(sample-mean)/count;105}"), colored

    # Exercise both column and page boundaries, including balanced last columns.
    rows = "".join(f"    begin{i:03d} = process(sample, count, average, start, finish, end{i:03d});\n"
                   for i in range(1, 81))
    for venue in ("ieee", "acm"):
        for wide in (False, True):
            key = "wide-trace" if wide else "trace"
            source.write_text(f"@import listings\n@article\n# Study\n\n:::code #{key} Test\n"
                              + rows + ":::\n\nAfter.\n", encoding="utf8")
            subprocess.run([cli, "build", source, book, "--style", mixed.with_name(venue + ".scss")],
                           check=True)
            for target in ("280x540", "612x792"):
                with export(target, "long-listing.pdf") as doc:
                    assert len(doc) > 1
                    spanning = wide and target == "612x792"
                    positions = {}
                    for i, page in enumerate(doc):
                        with export(target, "fragment.pdf", "--page", str(i + 1)) as one:
                            assert page.get_pixmap().digest == one[0].get_pixmap().digest
                        for x, y, _, _, word, *_ in page.get_text("words"):
                            if word.startswith(("begin", "end", "Listing", "After.")):
                                name = word.rstrip(");")
                                assert name not in positions
                                positions[name] = (i, x >= 306 and not spanning, y)
                    for i in range(1, 81):
                        first = positions[f"begin{i:03d}"]
                        last = positions[f"end{i:03d}"]
                        assert first[:2] == last[:2], (venue, target, i)
                        assert (first[2] == last[2]) == spanning
                    assert positions["Listing"][:2] == positions["begin001"][:2] == positions["begin002"][:2]
                    assert positions["begin079"][:2] == positions["begin080"][:2]
                    assert positions["After."] > positions["end080"]

    # An asymmetric, non-square source window detects both crop order and orientation.
    image = mixed.with_name("profile.png")
    (root / image.name).write_bytes(image.read_bytes())
    raw = fitz.Pixmap(str(image))
    manuscript = mixed.with_name("rotated-panels.md").read_text(encoding="utf8")
    source.write_text(manuscript.replace("@article", "@article\n@page 280 540 18 1 10\n"
                                         "@page 612 792 45 2 10"), encoding="utf8")
    subprocess.run([cli, "build", source, book], check=True)
    rows = [[bytes(raw.pixel(x, y)[:3]) for x in range(210, 630)] for y in range(248)]
    expected = set()
    for _ in range(3):
        rows = list(zip(*reversed(rows)))
        expected.add((len(rows[0]), len(rows), b"".join(b"".join(row) for row in rows)))
    assert len(expected) == 3
    for size in ("612x792", "280x540"):
        with export(size, "rotation.pdf") as doc:
            found = set()
            for i, page in enumerate(doc):
                # Render before extracting raw pixmaps so both caches start cold.
                with export(size, "rotation-index.pdf", "--page", str(i + 1)) as one:
                    assert page.get_pixmap().digest == one[0].get_pixmap().digest
                    def pixels(pdf, sheet):
                        result = []
                        for entry in sheet.get_images():
                            raster = fitz.Pixmap(pdf, entry[0])
                            result.append((raster.width, raster.height, raster.samples))
                        return result
                    images = pixels(doc, page)
                    assert images == pixels(one, one[0])
                    found.update(images)
            assert found == expected
            assert sum(len(page.get_links()) for page in doc) == 3
    for value in ("45", "90deg", "90 | rotate=180", "360", "9e1", "-450"):
        source.write_text(manuscript.replace("rotate=90", "rotate=" + value), encoding="utf8")
        result = subprocess.run([cli, "build", source, book], capture_output=True)
        assert result.returncode != 0 and b"rotate" in result.stderr, result.stderr

    # The parser and the wire format share the same panel limit.
    for count in (7, 12, 13):
        rows = "".join(f"  profile.png | #part{i} Label{i} | width=10%\n" for i in range(count))
        source.write_text("@import figures\n@article\n@page 612 792 45 1 10\n# Test\n"
                          f"See [#part{count - 1}].\n@panels #grid Group\n" + rows, encoding="utf8")
        result = subprocess.run([cli, "build", source, book], capture_output=True)
        if count > 12:
            assert result.returncode and b"panels" in result.stderr, result.stderr
        else:
            assert not result.returncode, result.stderr
            with export("612x792", "panel-limit.pdf") as doc:
                assert sum(len(page.get_image_info()) for page in doc) == count
                assert doc[0].search_for("Figure 1" + chr(96 + count)), doc[0].get_text()

    # Compare relative distances so font metrics and page origins cancel.
    source.write_text("""@import figures
@article
@page 280 540 18 1 10
@page 612 792 45 1 10
# Test
@figure #top Above
  profile.png | width=15% | caption=top
@figure #bottom Below
  profile.png | width=15%
@panels #pair Paired
  profile.png | #left First | width=15%
  profile.png | #right Second | width=15%
""", encoding="utf8")
    for css in ("image {caption-gap:0;}",
                "figure {caption-gap:11pt;} panels {caption-gap:7pt;} "
                "@media (max-width:360pt) { image#right {caption-gap:17pt;} }"):
        style.write_text(css, encoding="utf8")
        subprocess.run([cli, "build", source, book, "--style", style], check=True)
        if css.startswith("image"):
            baseline = {}
        for target in ("612x792", "280x540"):
            with export(target, "gaps.pdf") as doc:
                page = doc[0]
                images = [fitz.Rect(item["bbox"]) for item in page.get_image_info()]
                assert len(images) == 4
                captions = [page.search_for(name)[0] for name in ("Above", "Below", "First", "Second")]
                gaps = [images[0].y0 - captions[0].y1] + [
                    captions[i].y0 - images[i].y1 for i in range(1, 4)]
                if target not in baseline:
                    baseline[target] = gaps
                else:
                    delta = [round(x - y) for x, y in zip(gaps, baseline[target])]
                    assert delta == [11, 11, 7, 17 if target == "280x540" else 7], delta
                with export(target, "gaps-index.pdf", "--page", "1") as one:
                    assert page.get_pixmap().digest == one[0].get_pixmap().digest
    for value in ("-1pt", "257pt", "50%", "auto"):
        style.write_text("figure {caption-gap:" + value + ";}", encoding="utf8")
        assert subprocess.run([cli, "build", source, book, "--style", style],
                              capture_output=True).returncode != 0

    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", mixed.with_name("rotated-panels.md"), book, "--style",
                        mixed.with_name(venue + "-captions.scss")], check=True)
        for target in ("612x792", "280x540"):
            with export(target, "nested.pdf") as doc:
                assert sum(len(p.get_image_info()) for p in doc) == 3
                assert len({(item["page"], tuple(item["to"])) for p in doc
                            for item in p.get_links()}) == 3
    style.write_text('@use "base";', encoding="utf8")
    (root / "base.scss").write_text('@use "highlight";', encoding="utf8")
    result = subprocess.run([cli, "build", source, book, "--style", style], capture_output=True)
    assert result.returncode != 0 and b"cyclic @use" in result.stderr, result.stderr

    grid = mixed.with_name("panel-grid.md")
    for venue in ("acm", "ieee"):
        subprocess.run([cli, "build", grid, book, "--style", grid.with_name(venue+"-panels.scss")],
                       check=True)
        for target in ("612x792", "280x540"):
            with export(target, "panels.pdf") as doc:
                pictures = []
                labels = {}
                for i, page in enumerate(doc):
                    pictures.extend((i, fitz.Rect(img["bbox"])) for img in page.get_image_info())
                    for word in ("(a)", "(b)", "(c)"):
                        for rect in page.search_for(word):
                            labels[word] = (i, round(rect.y0))
                    with export(target, "panel-page.pdf", "--page", str(i + 1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest
                assert len(pictures) == len(labels) == 3
                if target == "612x792":
                    assert len(set(labels.values())) == 1, labels
                    assert len({round(box.y0) for _, box in pictures}) == 3
                    assert all(a.x1 < b.x0 for (_, a), (_, b) in zip(pictures, pictures[1:]))
                else:
                    assert all(i < j or a.y1 < b.y0 for (i, a), (j, b) in zip(pictures, pictures[1:]))
                    assert len({round(box.x0) for _, box in pictures}) == 1
    for field in ("panel-columns: 0", "panel-columns: 9", "panel-align: left"):
        style.write_text("panels {" + field + ";}", encoding="utf8")
        assert subprocess.run([cli, "build", grid, book, "--style", style],
                              capture_output=True).returncode != 0

    auto_table = mixed.with_name("auto-columns.md")
    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", auto_table, book, "--style", mixed.with_name(venue+".scss")],
                       check=True)
        for target in ("612x792", "280x540"):
            with export(target, "auto.pdf") as doc:
                assert len(doc) == 1
                page = doc[0]
                words = page.get_text("words")
                starts = [w[0] for w in words if w[4] == "Trial"]
                assert starts and sum(w[4] == "Measurement" for w in words) == len(starts)
                for cell in ("123456.7", "1.234567", "123.45", "0.0025", "0.015"):
                    assert sum(w[4] == cell for w in words) == 1, (venue, target, cell)
                dots = []
                for block in page.get_text("rawdict")["blocks"]:
                    for line in block["lines"]:
                        for span in line["spans"]:
                            chars = span["chars"]
                            if "".join(c["c"] for c in chars).strip().split(" ")[0] in ("123456.7", "1.234567", "123.45"):
                                x = next(c["origin"][0] for c in chars if c["c"] == ".")
                                dots.append(x - max(start for start in starts if start < x))
                assert len(dots) == 3 and max(dots) - min(dots) < 1, dots
                with export(target, "auto-page.pdf", "--page", "1") as one:
                    assert page.get_pixmap().digest == one[0].get_pixmap().digest
    for spec in ("auto*,*,*", "auto,auto", "auto,,*", "Auto,1*,*"):
        source.write_text(auto_table.read_text(encoding="utf8").replace("6*,auto,auto", spec),
                          encoding="utf8")
        assert subprocess.run([cli, "build", source, book], capture_output=True).returncode != 0


    # Align the mantissa relative to the repeated header, including the implicit
    # decimal before the exponent of an integer mantissa.
    scientific = mixed.with_name("scientific-values.md")
    readings = ("-12.30(4)e-3", "+0.1E-6", "7e-5", "2.500(12)e-6")
    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", scientific, book, "--style",
                        mixed.with_name(venue + ".scss")], check=True)
        for target in ("612x792", "280x540"):
            with export(target, "science.pdf") as doc:
                positions = {}
                for i, page in enumerate(doc):
                    starts = [w[0] for w in page.get_text("words") if w[4] == "Stage"]
                    for block in page.get_text("rawdict")["blocks"]:
                        for line in block["lines"]:
                            for span in line["spans"]:
                                chars = span["chars"]
                                text = "".join(c["c"] for c in chars)
                                for value in readings:
                                    if value in text:
                                        pivot = value.index("." if "." in value else "e")
                                        x = chars[text.index(value) + pivot]["origin"][0]
                                        positions[value] = x - max(start for start in starts if start < x)
                    with export(target, "science-page.pdf", "--page", str(i + 1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest
                assert set(positions) == set(readings), positions
                assert max(positions.values()) - min(positions.values()) < 1, positions

    for token in ("1e+", "2.0()", "3.4(2", "1e2e3", ".e1", "1(2)3"):
        source.write_text("@import tables\n@table\n  Label | Value\n  X | 12.345\n  Y | " + token,
                          encoding="utf8")
        subprocess.run([cli, "build", source, book], check=True)
        with export("280x540", "literal.pdf") as doc:
            words = {w[4]: w[2] for w in doc[0].get_text("words")}
            assert abs(words[token] - words["12.345"]) < 1, (token, words)


    # The two table syntaxes share vertical spacing but retain distinct column sizing.
    source.write_text("""@import tables
@article
@page 280 540 18 1 10
@page 612 792 45 1 10
# Spacing

| Plain | Value |
| --- | --- |
| Alpha | 1.2 |
| Beta | 2.3 |

@table #times Times
  Group | Value
  Gamma | 2.01
  Delta | 1.02
""" + "".join(f"  Sample{i:03d} | {i}.03\n" for i in range(100)), encoding="utf8")
    style.write_text("table {table-row-padding:2pt;} table > thead {table-row-padding:6pt;}"
                     "@media (max-width:360pt){table {table-row-padding:4pt;}"
                     "table > tr {table-row-padding:1pt;}}", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    for target, head_gap, body_gap, advanced, head in (
            ("612x792", 20, 16, 16, 20), ("280x540", 17, 14, 14, 17)):
        with export(target, "spacing.pdf") as doc:
            assert len(doc) > 1
            samples = []
            for i, page in enumerate(doc):
                rows = {w[4]: round(w[1]) for w in page.get_text("words")}
                if not i:
                    assert rows["Alpha"] - rows["Plain"] == head_gap
                    assert rows["Beta"] - rows["Alpha"] == body_gap
                    assert rows["Delta"] - rows["Gamma"] == advanced
                values = [key for key in rows if key.startswith("Sample")]
                samples.extend(values)
                assert rows[values[0] if i else "Gamma"] - rows["Group"] == head
                with export(target, "spacing-page.pdf", "--page", str(i+1)) as one:
                    assert page.get_pixmap().digest == one[0].get_pixmap().digest
            assert samples == [f"Sample{i:03d}" for i in range(100)]
    for value in ("-1pt", "73pt", "20%", "large"):
        style.write_text("table { table-row-padding: " + value + "; }", encoding="utf8")
        assert subprocess.run([cli, "build", source, book, "--style", style],
                              capture_output=True).returncode != 0


    # Reuse the long mixed table and compare a single conditional archive
    # with independently compiled fixed styles at both target widths.
    source.write_text(source.read_text(encoding="utf8").replace(
        "  Group | Value", "  widths: 9*,auto\n  Group | Value"), encoding="utf8")
    wide = "table {font-size:11pt; color:#123456;} table > thead {font-size:12pt;}"
    narrow = ("table {font-size:8pt; color:#185521;}"
              "table > thead {font-size:9pt; color:#812341;}")
    style.write_text(wide + "@media (max-width:360pt){" + narrow + "}", encoding="utf8")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    for target, css, size, ink, title_ink in (("612x792", wide, 11, 0x123456, 0x123456),
                                              ("280x540", narrow, 8, 0x185521, 0x812341)):
        fixed = root / "fixed.typs"
        style.write_text(css, encoding="utf8")
        subprocess.run([cli, "build", source, fixed, "--style", style], check=True)
        reference = root / "fixed.pdf"
        subprocess.run([cli, "export", fixed, reference, "--target", target, "--format", "pdf"],
                       check=True)
        with fitz.open(reference) as expected, export(target, "responsive-table.pdf") as doc:
            assert len(doc) == len(expected) > 1
            for i, page in enumerate(doc):
                spans = {span["text"]: (span["size"], span["color"])
                         for block in page.get_text("dict")["blocks"]
                         for line in block["lines"] for span in line["spans"]}
                assert spans["Group"] == (size + 1, title_ink)
                if not i:
                    assert spans["Plain"] == (size + 1, title_ink)
                    assert spans["Alpha"] == spans["Gamma"] == (size, ink)
                assert page.get_pixmap().digest == expected[i].get_pixmap().digest
                with export(target, "responsive-page.pdf", "--page", str(i+1)) as one:
                    assert page.get_pixmap().digest == one[0].get_pixmap().digest


    source.write_text("@import tables\n@article\n@page 280 540 18 1 10\n"
                      "@page 612 792 45 1 10\n# Timings\n@table #times Results\n"
                      "  groups: Input | Serial | > | Parallel | >\n"
                      "  Trial | Mean | P95 | Mean | P95\n" +
                      "".join(f"  R{i:03d} | 1.23 | 2.2 | 0.3 | 0.4\n" for i in range(100)),
                      encoding="utf8")
    subprocess.run([cli, "build", source, book], check=True)
    for target in ("280x540", "612x792"):
        with export(target, "groups.pdf") as doc:
            assert len(doc) > 1
            ids = []
            for i, page in enumerate(doc):
                words = page.get_text("words")
                ids.extend(w[4] for w in words if w[4].startswith("R0"))
                assert not any(w[4] == ">" for w in words)
                labels = [w for w in words if w[4] in ("Mean", "P95")]
                assert len(labels) == 4
                for name, j in (("Serial", 0), ("Parallel", 2)):
                    title, = [w for w in words if w[4] == name]
                    mid = sum(w[0]+w[2] for w in labels[j:j+2]) / 4
                    assert abs((title[0]+title[2])/2-mid) < 2 and title[1] < labels[j][1]
                with export(target, "groups-page.pdf", "--page", str(i+1)) as one:
                    assert one[0].get_pixmap().digest == page.get_pixmap().digest
            assert ids == [f"R{i:03d}" for i in range(100)]
    for groups in ("> | Team", "Team | ", "Team | ^", "Team | > | Other"):
        source.write_text(f"@import tables\n@table\n  groups: {groups}\n  A|B\n  a|b",
                          encoding="utf8")
        assert subprocess.run([cli, "build", source, book], capture_output=True).returncode != 0
    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", mixed.with_name("grouped-table.md"), book,
                        "--style", mixed.with_name(venue+".scss")], check=True)


    # Group-qualified columns share the same vertical scale, even after reflow.
    comparison = mixed.with_name("compare-series.md")
    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", comparison, book, "--style",
                        mixed.with_name(venue+".scss")], check=True)
        for target in ("612x792", "280x540"):
            with export(target, "compare.pdf") as doc:
                text = "".join(page.get_text() for page in doc)
                for key in ("Serial.P50", "Parallel.P50", "Serial.P95", "Parallel.P95"):
                    assert text.count(key) == 1
                bars = [op for page in doc for op in page.get_drawings()
                        if op["type"] in ("f", "fs") and op["rect"].width > 10 and op["rect"].height > 1]
                assert len(bars) == 8
                scale = bars[3]["rect"].height / 16
                for op, value in zip(bars, [2, 4, 8, 16, 2.5, 3.2, 4, 6.4]):
                    assert abs(op["rect"].height - value * scale) < 1
                for i, page in enumerate(doc):
                    with export(target, "compare-page.pdf", "--page", str(i+1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest
    for invalid in ("P50", "Unknown.P50", "Serial.P50, Serial.P50", "Serial.P50,"):
        source.write_text(comparison.read_text(encoding="utf8").replace(
            "Serial.P50, Parallel.P50", invalid), encoding="utf8")
        assert subprocess.run([cli, "build", source, book], capture_output=True).returncode != 0


    # Numeric positions, unlike category slots, preserve irregular sample intervals.
    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", mixed.with_name("scatter.md"), book,
                        "--style", mixed.with_name(venue + ".scss")], check=True)
        for target in ("612x792", "280x540"):
            with export(target, "scatter.pdf") as doc:
                marks = [op["rect"] for page in doc for op in page.get_drawings()
                         if op["type"] in ("f", "fs") and op["rect"].height > 2]
                assert len(marks) == 17, marks
                for series in (marks[:5], marks[7:12], marks[12:]):
                    x = [rect.x0 for rect in series]
                    for pos, seconds in zip(x, (0, 1, 2, 5, 10)):
                        assert abs(pos - (x[0] + (x[-1]-x[0])*seconds/10)) < 1
                assert marks[4].contains(marks[11])
                assert abs(marks[13].y0 - marks[14].y0) < 0.1
                for i, page in enumerate(doc):
                    with export(target, "scatter-page.pdf", "--page", str(i+1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest
    for points in ("-2 -4\n  -2 4", "1e-3,0\n  2e-3,0", "0 0"):
        source.write_text("@import charts\n@scatter\n  " + points, encoding="utf8")
        subprocess.run([cli, "build", source, book], check=True)
        with export("280x540", "constant.pdf") as doc:
            marks = [op["rect"] for op in doc[0].get_drawings() if op["type"] == "f"]
            assert len(marks) == len(points.splitlines())
            if points.startswith("-2"):
                assert marks[0].x0 == marks[1].x0 and marks[0].y0 > marks[1].y0
    for scale in ("log-x", "log-y", "log-log"):
        source.write_text(f"@import charts\n@scatter\n  scale: {scale}\n  1 1\n  10 10\n  100 100", encoding="utf8")
        subprocess.run([cli, "build", source, book, "--style", mixed.with_name("ieee.scss")], check=True)
        with export("280x540", "log.pdf") as doc:
            a, b, c = [op["rect"] for op in doc[0].get_drawings() if op["type"] == "f"]
            for axis, logarithmic in (("x0", scale != "log-y"), ("y0", scale != "log-x")):
                lo, mid, hi = [getattr(r, axis) for r in (a, b, c)]
                assert abs((mid-lo)/(hi-lo) - (0.5 if logarithmic else 1/11)) < .01
            with export("280x540", "log-page.pdf", "--page", "1") as one:
                assert one[0].get_pixmap().digest == doc[0].get_pixmap().digest
    for bad in ("scale: log-x\n  0 1", "scale: log-y\n  1 -2", "scale: ln\n  1 2",
                "A 1", "1e999 1", "1 NaN", "1 2 3", "1 1\n  1.00000000000001 2",
                "\n  ".join(f"{i} 1" for i in range(201))):
        source.write_text("@import charts\n@scatter\n  " + bad, encoding="utf8")
        assert subprocess.run([cli, "build", source, book], capture_output=True).returncode != 0

    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", mixed.with_name("title-links.md"), book,
                        "--style", mixed.with_name(venue + ".scss")], check=True)
        for target in ("612x792", "280x540"):
            with export(target, "titles.pdf") as doc:
                links = destinations(doc[0])
                assert list(links) == ["Trial 3", "Trial 1", "Trial 2"], links
                positions = [(links[key][0], links[key][1].x, links[key][1].y)
                             for key in ("Trial 1", "Trial 2", "Trial 3")]
                assert len(set(positions)) == 3
                for i, page in enumerate(doc):
                    with export(target, "title-page.pdf", "--page", str(i+1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest

    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", mixed.with_name("continued-table.md"), book,
                        "--style", mixed.with_name(venue + ".scss")], check=True)
        for target in ("612x792", "280x540"):
            with export(target, "continued.pdf") as doc:
                words = [w[4] for page in doc for w in page.get_text("words")]
                assert words.count("remaining") == words.count("Control") - 1 > 0
                assert all(words.count(f"R{i:03}") == 1 for i in range(1, 91))
                assert len(destinations(doc[0])) == 1
                for i, page in enumerate(doc):
                    with export(target, "continued-page.pdf", "--page", str(i+1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest

    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", mixed.with_name("merged-cells.md"), book,
                        "--style", mixed.with_name(venue + ".scss")], check=True)
        for target in ("612x792", "280x540"):
            with export(target, "merged.pdf") as doc:
                words = [w[4] for page in doc for w in page.get_text("words")]
                assert words.count("Default") == 1 and ">" not in words and "^" not in words
                bars = [op["rect"].height for page in doc for op in page.get_drawings()
                        if op["type"] in ("f", "fs") and op["rect"].height > 2 * op["rect"].width]
                assert len(bars) == 12, bars
                assert [i for i in range(6) if abs(bars[i]-bars[i+6]) < .01] == [0, 3]
                assert len(destinations(doc[0])) == 1
                for i, page in enumerate(doc):
                    with export(target, "merged-page.pdf", "--page", str(i+1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest

    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", mixed.with_name("rule-spacing.md"), book,
                        "--style", mixed.with_name(venue + "-rules.scss")], check=True)
        for target, gap in (("612x792", 4), ("280x540", 2)):
            with export(target, "rules.pdf") as doc:
                rows = {w[4]: w[1] for page in doc for w in page.get_text("words")}
                pitch = rows["A2"] - rows["A1"]
                assert "(continued)" not in rows
                assert rows["A1"] < 300, rows
                assert abs(rows["A3"] - rows["A2"] - pitch - 2*gap) < .1, rows
                assert abs(rows["A4"] - rows["A3"] - pitch) < .1
                assert abs(rows["B2"] - rows["B1"] - pitch - 2*gap) < .1
                # A wrapped table reference may have two rectangles for one destination.
                targets = {(link["page"], link["to"].x, link["to"].y)
                           for page in doc for link in page.get_links()}
                assert len(targets) == 2
                for i, page in enumerate(doc):
                    with export(target, "rules-page.pdf", "--page", str(i+1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest
    for value in ("-1pt", "73pt", "20%", "wide"):
        style.write_text("table { table-rule-gap: " + value + "; }", encoding="utf8")
        assert subprocess.run([cli, "build", source, book, "--style", style],
                              capture_output=True).returncode != 0

    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", grid, book, "--style", grid.with_name(venue+"-weighted.scss")],
                       check=True)
        for target in ("612x792", "280x540"):
            with export(target, "weighted.pdf") as doc:
                images = [fitz.Rect(img["bbox"]) for p in doc for img in p.get_image_info()]
                assert len(images) == 3
                a, b, c = images
                assert abs(b.width-c.width) <= 1
                if target == "612x792":
                    assert abs(a.width-2*b.width) <= 2, images
                    assert a.x1 < b.x0 < b.x1 < c.x0
                else:
                    assert abs(a.width-b.width) <= 1
                assert len({(l["page"], l["to"].x, l["to"].y)
                            for p in doc for l in p.get_links()}) == 3
                for i, page in enumerate(doc):
                    with export(target, "weighted-page.pdf", "--page", str(i+1)) as one:
                        assert page.get_pixmap().digest == one[0].get_pixmap().digest
    for value in ("0", "101", "1.5", "2pt"):
        style.write_text("panels > image#full {panel-weight:" + value + ";}", encoding="utf8")
        assert subprocess.run([cli, "build", grid, book, "--style", style],
                              capture_output=True).returncode != 0

    # A tall panel group keeps each panel caption under its image and the group caption after the panels.
    import shutil
    shutil.copyfile(grid.with_name("profile.png"), root / "profile.png")
    source.write_text("""@import figures
@article
# Profiles

@panels #profiles A pair of narrow sampling windows for comparison across trials
  profile.png | #left Left interval | crop=0,0,60,248
  profile.png | #right Right interval | crop=400,0,60,248
""", encoding="utf8")
    for venue in ("ieee", "acm"):
        subprocess.run([cli, "build", source, book, "--style", grid.with_name(venue+"-panels.scss")],
                       check=True)
        with export("280x540", "tall.pdf") as doc:
            images = [(p.number, fitz.Rect(img["bbox"])) for p in doc for img in p.get_image_info()]
            assert len(images) == 2
            first, second = images
            assert first[0] <= second[0]
            caption_page = None
            for i, page in enumerate(doc):
                hits = page.search_for("across trials")
                if hits:
                    caption_page = i
                    caption_box = hits[0]
            assert caption_page is not None and caption_page >= second[0]
            if caption_page == second[0]:
                assert caption_box.y0 >= second[1].y1
            for i, (number, rect) in enumerate(images):
                page = doc[number]
                assert page.search_for(("(a)", "(b)")[i])[0].y0 >= rect.y1
                with export("280x540", "tall-page.pdf", "--page", str(number+1)) as one:
                    assert page.get_pixmap().digest == one[0].get_pixmap().digest
