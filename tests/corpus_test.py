"""Offline checks for complete third-party sources (see corpus/README.md)."""
from collections import Counter
from layout_quality import report
import hashlib
import html
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import time

try:
    import fitz
except ImportError:
    sys.exit(77)

DATA = Path(__file__).with_name("corpus").resolve()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def plain(s):
    return " ".join(s.split()).translate(str.maketrans("$<>@", "＄＜＞＠"))


def manual(name):
    raw = (DATA / (name + ".html")).read_text(encoding="utf8")
    raw = re.sub(r"<!--.*?-->", "", raw, flags=re.S)
    out = ["@import listings\n@article\n@page 680 860 40 1 10", "# " + name]
    ids = re.findall(r'<h[234]\b[^>]* id="([^"]+)"', raw)
    anchors = {key: f"section{i}" for i, key in enumerate(ids)}

    def link(match):
        target, label = match.groups()
        if target not in anchors:
            return label
        return f"[{label}](#{anchors[target]})"

    code = 0
    for part in re.split(r"(<pre\b.*?</pre>|<h[234]\b.*?</h[234]>)", raw, flags=re.S):
        if not part.startswith(("<pre", "<h")):
            part = re.sub(r'<a href="#([^"]+)">(.*?)</a>', link, part, flags=re.S)
        content = html.unescape(re.sub(r"<[^>]+>", "", part))
        if part.startswith("<pre"):
            code += 1
            out.append(f":::code #code{code} Go\n" + content.strip("\n").expandtabs(4) + "\n:::")
        elif part.startswith("<h"):
            key = re.search(r'id="([^"]+)"', part)
            anchor = " {#" + anchors[key[1]] + "}" if key else ""
            out.append("## " + plain(content) + anchor)
        else:
            out.extend(plain(p) for p in re.split(r"\n\s*\n", content) if p.strip())
    return "\n\n".join(out)


def source(case):
    if case in ("asm", "go_spec"):
        return manual(case)
    raw = (DATA / (case + ".txt")).read_text(encoding="utf8")
    if case == "austen":
        return "@page 320 480 30 1 12\n\n" + raw
    return "@page 595 842 42 1 12\n\n" + raw


def render(folder, body, options=()):
    md = folder / "input.md"
    md.write_text(body, encoding="utf8")
    size = "x".join(re.search(r"@page (\d+) (\d+)", body).groups())
    subprocess.run([cli, "build", md, folder / "out.typs", *fonts, *options], check=True)
    subprocess.run([cli, "export", folder / "out.typs", folder / "out.pdf",
                    "--target", size, "--format", "pdf"], check=True)
    return fitz.open(folder / "out.pdf")


def paper(folder, case):
    citation = {"3009": "Henikoff et al., 2011", "3020": "Silling et al., 2007",
                "3022": "Staggs et al., 2018"}[case]
    out = ["@import figures\n@article\n@page 612 792 42 2 10"]
    index = 0
    with fitz.open(DATA / (case + ".pdf")) as original:
        for page in original:
            # The 650-pixel JOSS masthead repeats on each page.
            pictures = [fitz.Rect(i["bbox"]) for i in page.get_image_info()
                        if i["width"] != 650 and i["width"] > 30]
            if case == "3020" and page.number == 1:
                # The second NLMech diagram combines vector paths and small bitmaps.
                pictures = [fitz.Rect(295, 418, 425, 555)]
            for block in page.get_text("blocks"):
                s = plain(block[4])
                if case == "3020" and page.number == 1 and 418 <= block[1] < 555:
                    continue  # Already in the diagram.
                if s == "References":
                    out.append("## References {#refs}")
                elif s.startswith(citation.split()[0] + ",") and "(" + citation[-4:] + ")" in s:
                    out.extend(["### " + citation + " {#entry}", s])
                elif re.match(r"Figure \d+:", s):
                    index += 1
                    pic = pictures.pop(0)
                    page.get_pixmap(clip=pic, matrix=fitz.Matrix(2, 2)).save(folder / f"{index}.png")
                    out.append(f"@figure #fig{index} {s.split(':', 1)[1].strip()}\n"
                               f"  {index}.png | width=90% | caption=bottom")
                elif s:
                    s = s.lstrip("#")
                    out.append(s.replace(citation, citation + " [#entry]"))
            require(not pictures, f"Unmatched figure on page {page.number}")
    out[1] = "# " + out[1]
    style = folder / "float.scss"
    style.write_text("figure { float: top; }", encoding="utf8")
    with render(folder, "\n\n".join(out), ["--style", style]) as doc:
        from real_documents import check_paper
        check_paper(doc)
        entry = next(n for level, title, n in doc.get_toc() if level == 2 and citation in title)
        require(any(link.get("page") == entry - 1 for p in doc for link in p.get_links()),
                "Citation does not lead to its entry")
        images = [(p, fitz.Rect(im["bbox"])) for p in doc for im in p.get_image_info()]
        require(len(images) == index == (5 if case == "3009" else 2), "Missing float")
        for p, rect in images:
            require(42 <= rect.y0 < rect.y1 <= 750 and (42 <= rect.x0 < rect.x1 <= 306
                    or 306 <= rect.x0 < rect.x1 <= 570), "Float outside column")
            require(any(w[4] == "Figure" and 0 <= w[1] - rect.y1 < 10 and abs(w[0] - rect.x0) < 20
                        for w in p.get_text("words")), "Detached caption")
        require(any(abs(r.y0 - 42) < 1 for _, r in images), "No top float")
        print(case, len(doc))


def native_math(folder, case):
    body = (DATA / (case + ".md")).read_text(encoding="utf8")
    equation = body.split("$$")[1].strip()
    for width in (595, 340):
        layout = body.replace("@page 595", f"@page {width}")
        with render(folder, layout) as doc:
            page = doc[0]
            text = page.get_text()
            markers = ["Theorem 1.1", "Proof.", equation, r"\square", "See theorem 1.1"]
            positions = [text.index(m) for m in markers]
            require(positions == sorted(positions) and page.get_links(), "Broken theorem flow")
            paths = page.get_drawings()
            require(len(paths) > 10 and all(41 <= path["rect"].x0 <= path["rect"].x1 <= width - 41
                                          for path in paths), "Formula missing or out of bounds")


def check_manual(doc, case, body):
    asm = case == "asm"
    toc = doc.get_toc()
    require(len(toc) == (15 if asm else 133) and all(1 <= n <= len(doc) for _, _, n in toc),
            "Incomplete outline")
    # PDF links can split across lines. Count destinations against the
    # corresponding outline entries, including headings without HTML ids.
    targets = Counter(re.findall(r'\]\(#(section\d+)\)', body))
    require(len(targets) == (1 if asm else 100), "Missing manual reference targets")
    links = Counter((link["page"], link["to"].y) for page in doc for link in page.get_links()
                    if link["kind"] == fitz.LINK_GOTO)
    headings = [line for line in body.splitlines() if line.startswith("## ")]
    for heading, entry in zip(headings, doc.get_toc(False), strict=True):
        anchor = re.search(r'\{#(section\d+)\}$', heading)
        if anchor and anchor[1] in targets:
            position = (entry[2] - 1, entry[3]["to"].y)
            require(links[position] >= targets[anchor[1]], f"Missing links to {heading}")
    if asm:
        page = next(p for p in doc if "MOVW $0, R1" in p.get_text())
        require(page.search_for("MOVW")[0].x0 > page.search_for("label:")[0].x0,
                "Lost code indentation")
    else:
        require('Production  = production_name "=" [ Expression ] "." .' in doc[0].get_text(),
                "Grammar listing changed")


def check_language(doc, case, body):
    name = "NotoSansDevanagari" if case == "hi" else "NotoSansArabic"
    extracted = []
    for page in doc:
        content, folio = page.get_text().strip().rsplit("\n", 1)
        require(folio == str(page.number + 1), "Missing folio")
        extracted.append(content)
        traces = page.get_texttrace()
        require(all(any(s["font"].startswith(f) for s in traces) for f in (name, "NotoSerif")),
                "Missing fallback font")
        require(all(c[1] != 0 for s in traces for c in s["chars"]), "Missing glyph")
    require("".join("".join(extracted).split()) == "".join(body.split()), "Logical order changed")
    # Inspect painted positions independently from the PDF's logical reading order.
    chars = [c for s in doc[0].get_texttrace() for c in s["chars"]]
    four = next(c for c in chars if c[0] == ord("4"))
    zero = next(c for c in chars if c[0] == ord("0"))
    letters = [c for c in chars if abs(c[2][1] - four[2][1]) < 2 and chr(c[0]).isalpha()]
    require(four[2][0] < zero[2][0] and any(c[2][0] < four[2][0] for c in letters)
            and any(c[2][0] > zero[2][0] for c in letters), "Displaced version number")
    if case != "hi":
        require(any(c[0] == ord(body[0]) and c[2][0] > zero[2][0] for c in letters),
                "RTL title starts on the wrong side")


def check_textbook(doc, body, pages, figures, display_count):
    require(len(doc) == pages and not doc.is_repaired, "Book index disagrees with PDF")
    toc = doc.get_toc()
    chapters = [title.split()[1] for _, title, _ in toc if title.startswith("Chapter ")]
    require(len(toc) == body.count("\n## ") + body.count("\n### ") and
            chapters == "I. II. III. IV. V. VI. VII. VIII. IX. X.".split(), "Missing chapters")
    titles = [title for level, title, _ in toc if level == 2]
    sample = "9. nth Roots." if display_count == 639 else r"12. The number \sqrt{2}."
    require(sample in titles and all("…" not in title for title in titles),
            "Inline math missing from section bookmarks")
    sections = [title.split(".", 1)[0] for title in titles]
    expected = re.findall(r"^### ([0-9]+)\. ", body, re.M)
    require(sections == expected and len(expected) == (115 if display_count == 639 else 195),
            "Missing or renumbered textbook sections")
    require([n for _, _, n in toc] == sorted(n for _, _, n in toc), "Chapter order")

    for _, title, n in toc:
        if title.startswith("Chapter "):
            page = doc[n-1]
            require(page.get_text().startswith("Chapter "), f"Mid-page chapter on {n}")
            lines = [line for block in page.get_text("dict", flags=0)["blocks"]
                     for line in block.get("lines", [])]
            # A balanced chapter title can occupy several lines.
            following = next(i for i, line in enumerate(lines)
                             if line["spans"][0]["size"] != lines[0]["spans"][0]["size"])
            gap = lines[following]["bbox"][1] - lines[following - 1]["bbox"][3]
            require(4 <= gap <= 16, f"Chapter opening gap on {n}: {gap}")

    if display_count == 639:
        intro = "In (4) we assign"
        page = next(p for p in doc if intro in p.get_text())
        require("0 = ax_1^2" in page.get_text().split(intro, 1)[1],
                "Quadratic identities separated from their introduction")
    else:
        intro = "can be found such that"
        page = next(p for p in doc if intro in p.get_text())
        require(r"|\phi(n)" in page.get_text().split(intro, 1)[1],
                "Limit inequality separated from its proof introduction")

    equations = re.findall(r"^ *\$\$\n *(.+)\n *\$\$$", body, re.M)
    require(len(equations) == display_count and
            max(map(len, equations)) >= (700 if display_count == 639 else 1000), "Shortened book")
    # MuPDF may coalesce consecutive backslashes at identical coordinates.
    # Inspect ActualText directly to preserve matrix and alignment row separators.
    expected_tags = Counter(re.findall(r"\\tag\{(\d+'*)\}", body))
    require(sum(expected_tags.values()) == (151 if display_count == 639 else 145),
            "Missing source tags")
    captions = re.findall(r"^@figure #\w+ (Fig\. \w+)$", body, re.M)
    seen_captions = []
    pending = Counter(equations)
    labels = []
    proof = None
    spans = []
    images = 0
    for page in doc:
        n = page.number + 1
        text = page.get_text()
        require(text.strip().endswith("\n" + str(n)), f"Blank page or wrong folio {n}")
        images += len(page.get_images())
        seen_captions.extend(re.findall(r"^Fig\. \w+$", text, re.M))
        # Check the painted margin label, independently of the formula's ActualText.
        right = page.rect.width - (26 if page.rect.width == 390 else 42)
        for word in page.get_text("words"):
            match = re.fullmatch(r"\((\d+'*)\)", word[4])
            if match and abs(word[2] - right) <= 2:
                expected_tags[match[1]] -= 1
        for match in re.finditer(r"^(Theorem|Lemma|Corollary|Proposition) (\d+\.\d+)\.", text, re.M):
            labels.append(match.groups())
        content = text.strip().rsplit("\n", 1)[0].strip()
        require(not content.endswith("Proof.") and not content.startswith(r"\square"),
                f"Stranded proof boundary on {n}")
        for marker in re.findall(r"^Proof\.|\\square", text, re.M):
            if marker == "Proof.":
                require(proof is None, f"Unfinished proof on page {n}")
                proof = n
            else:
                require(proof is not None, f"Orphan proof end on page {n}")
                spans.append((proof, n))
                proof = None

        for token in re.findall(rb"/ActualText <FEFF([0-9A-F]+)>", page.read_contents()):
            tex = bytes.fromhex(token.decode("ascii")).decode("utf-16-be")
            if pending.get(tex):
                pending[tex] -= 1
        for kind, rect in page.get_bboxlog():
            if kind == "fill-path":
                require(page.rect.contains(rect), f"Vector outside page {n}: {rect}")

    expected = re.findall(r"^@(theorem|lemma|corollary|proposition) #", body, re.M)
    require([name.lower() for name, _ in labels] == expected and len(set(labels)) == len(labels),
            "Statement order or numbering changed")
    require(images == figures, f"Expected {figures} diagrams, found {images}")
    require(len(captions) == figures and seen_captions == captions, "Figure label order changed")
    require(not +expected_tags, f"Missing or misaligned equation labels: {+expected_tags}")
    require(not +pending, f"Missing display math: {list(+pending)[:1]}")
    require(proof is None and len(spans) == body.count("\n@proof\n") == 3, "Incomplete proof")
    print(pages, "pages,", len(equations), "displays,", len(labels), "statements,", spans, flush=True)
    return spans


def check_paragraph_quality(case, size, counts, visual):
    # Leave about 10% headroom over the measured 42/13 and 134/68 tails.
    # Guard against buying shorter paragraphs with excessive word spacing.
    limits = {
        ("29785", "390x540"): (47, .0035),
        ("29785", "595x842"): (15, .0026),
        ("38769", "390x540"): (148, .0031),
        ("38769", "595x842"): (75, .0022),
    }
    tails, variance = limits[case, size]
    require(counts.get("runt", 0) <= tails and visual["variance_em2"] <= variance,
            f"{case} {size}: paragraph regression {counts}, variance {visual['variance_em2']}")


def textbook(folder, case):
    native_math(folder, case)
    source_path = DATA / (case + "-full.md")
    body = source_path.read_text(encoding="utf8")
    book = folder / "textbook.typs"
    budget, figures, display_count = (64, 26, 639) if case == "29785" else (128, 75, 2097)
    subprocess.run([cli, "build", source_path, book, *fonts, "--math-budget-mib", str(budget),
                    "--style", DATA.parents[1] / "examples/textbook.scss"],
                   check=True)
    indexes = dict(line.split() for line in subprocess.check_output(
        [cli, "indexes", book], text=True).splitlines())
    require(int(indexes["390x540"]) > int(indexes["595x842"]) >= 100, "No full-book reflow")
    for size in ("390x540", "595x842"):
        pdf = folder / f"{size}.pdf"
        args = ["--target", size, "--format", "pdf"]
        result = subprocess.run([cli, "export", book, pdf, *args], check=True,
                                stderr=subprocess.PIPE, text=True)
        with fitz.open(pdf) as doc:
            quality = report(case, size, doc, result.stderr)
            visual = quality["visual"]
            require(not quality["comparison"]["regressions"],
                    f"Visual baseline regression: {quality['comparison']}")
            require(visual["word_gaps"] >= 20000 and visual["displays"] >= .8 * display_count,
                    f"Insufficient visual samples: {visual}")
            require(visual["rivers"] == 0 and
                    visual["tight"] == 0 and
                    all(.5 <= visual[key] <= 1.5 for key in ("above_em", "below_em")),
                    f"Visual regression: {visual}")
            counts = quality["counts"]
            check_paragraph_quality(case, size, counts, visual)
            require(quality["clean_pct"] >= 55 and quality["small_math"] == 0,
                    f"Layout quality regression: {quality}")
            first_image = next(img for page in doc for img in page.get_images())
            original = fitz.Pixmap(str(DATA / re.search(r"figures/[^ ]+png", body)[0]))
            require(first_image[2] < original.width, "Expected trimmed white border")
            require(not {"tex_spacing", "stranded_chapter", "duplicate_number",
                         "stranded_section", "orphan_math_intro", "generic_caption"}.intersection(counts),
                    f"Layout defects: {counts}")
            spans = check_textbook(doc, body, int(indexes[size]), figures, display_count)
            if size == "390x540":
                crossing = [(a, b) for a, b in spans if b > a]
                require(crossing, "No proof crosses a page boundary")
                for n in crossing[0]:
                    single = folder / "one.pdf"
                    subprocess.run([cli, "export", book, single, *args, "--page", str(n)], check=True)
                    with fitz.open(single) as part:
                        require(len(part) == 1 and part[0].get_pixmap().digest ==
                                doc[n-1].get_pixmap().digest, f"Proof seek mismatch on page {n}")


def book(folder):
    md = folder / "book.md"
    raw = source("austen")
    md.write_text(raw, encoding="utf8")
    output = folder / "watch.typs"
    log = folder / "watch.log"
    command = [cli, "build", md, output, *fonts]
    with log.open("wb") as stream:
        process = subprocess.Popen([*command, "--watch"], stderr=stream)

        def wait(count):
            deadline = time.monotonic() + 120
            while time.monotonic() < deadline and process.poll() is None:
                lines = [s for s in log.read_text(encoding="utf8").splitlines()
                         if s.startswith("watch: built") and "compile_ms=" in s]
                if len(lines) >= count:
                    print(lines[-1], flush=True)
                    return lines[-1]
                time.sleep(.2)
            raise ValueError(log.read_bytes()[-600:])

        try:
            wait(1)
            before = output.read_bytes()
            require(raw.count("CHAPTER XXX.") == 1, "Unexpected edition")
            edit = folder / "edit.md"
            edit.write_text(raw.replace("CHAPTER XXX.", "CHAPTER XXX. Revised"), encoding="utf8")
            edit.replace(md)
            result = wait(2)
            require(re.search(r"reused_(paragraphs|measurements)=[1-9]", result), "No reuse")
            require(output.read_bytes() != before, "Stale watch output")
        finally:
            process.terminate()
            process.wait(timeout=10)
    fresh = folder / "clean.typs"
    subprocess.run([cli, "build", md, fresh, *fonts], check=True)
    require(output.read_bytes() == fresh.read_bytes(), "Incremental build differs")
    options = ["--target", "320x480", "--format", "pdf"]
    pdf = folder / "book.pdf"
    subprocess.run([cli, "export", output, pdf, *options], check=True)
    with fitz.open(pdf) as doc:
        require(len(doc) >= 300, "Book too short")
        pages = int(subprocess.check_output([cli, "indexes", output]).split()[1])
        require(pages == len(doc), "Index mismatch")
        for n in [pages, 1, pages // 2]:
            single = folder / "one.pdf"
            start = time.monotonic()
            subprocess.run([cli, "export", output, single, *options, "--page", str(n)], check=True)
            print(n, "seek seconds", time.monotonic() - start)
            with fitz.open(single) as part:
                require(len(part) == 1 and part[0].get_pixmap().digest ==
                        doc[n-1].get_pixmap().digest, "Page mismatch")
    if sys.platform.startswith("linux"):
        import resource
        peak = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
        print("peak KiB", peak)
        require(0 < peak < 1024 * 1024, "Exceeded 1 GiB peak RSS")


if __name__ == "__main__":
    cli, group, *fonts = sys.argv[1:]
    for line in (DATA / "SHA256SUMS").read_text(encoding="ascii").splitlines():
        expected, name = line.split()
        content = (DATA / name).read_bytes()
        if name.endswith((".txt", ".md", ".html")):
            content = content.replace(b"\r\n", b"\n")
        require(hashlib.sha256(content).hexdigest() == expected, f"Corpus changed: {name}")
    for case in group.split(","):
        print("Checking", case, flush=True)
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            if case == "austen":
                book(folder)
            elif case in ("29785", "38769"):
                textbook(folder, case)
            elif case.isdigit():
                paper(folder, case)
            else:
                body = source(case)
                with render(folder, body) as doc:
                    if case in ("asm", "go_spec"):
                        check_manual(doc, case, body)
                    else:
                        check_language(doc, case, body.split("\n\n", 1)[1])
                    print(case, len(doc))
