from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)

try:
    import pypdfium2 as pdfium
except ImportError:
    pdfium = None

cli, examples, fonts = map(Path, sys.argv[1:])
with tempfile.TemporaryDirectory() as tmp:
    for name in ("ieee", "acm"):
        book = Path(tmp) / (name + ".typs")
        pdf = book.with_suffix(".pdf")
        subprocess.run([cli, "build", examples / (name + ".md"), book, "--style",
                        examples / (name + ".scss"), "--font", fonts / "NotoSerif.ttf",
                        "--font-italic", fonts / "NotoSerifItalic.ttf"], check=True)
        for target in ("612x792", "280x540"):
            for options in ([], ["--page", "1"]):
                subprocess.run([cli, "export", book, pdf, "--target", target,
                                "--format", "pdf", *options], check=True)
                with fitz.open(pdf) as doc:
                    fonts_used = {font[0] for page in doc for font in page.get_fonts()}
                    assert fonts_used
                    for xref in fonts_used:
                        assert doc.extract_font(xref)[3], (name, target, xref)
                    text = " ".join(" ".join(page.get_text() for page in doc).split())
                    assert "Abstract" in text
                    if not options:
                        assert "References" in text or "REFERENCES" in text
                        assert "Misses" in text if name == "ieee" else "extrema" in text

# Exercise discretionary glyphs with both base PDF faces and shaped fonts.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    source, sheet = root / "word.md", root / "word.scss"
    word = "characteristically"
    source.write_text("@article\n# Test\n" + word + "\n\nwell-known", encoding="utf8")
    sheet.write_text("@page test {size:160pt 400pt; margin:44pt; column-count:1; font-size:12pt;}"
                     "p { hyphens:auto; text-wrap:pretty; }", encoding="utf8")
    for args in ([], ["--font", fonts / "NotoSerif.ttf"]):
        book = root / "word.typs"
        subprocess.run([cli, "build", source, book, "--style", sheet, *args], check=True)
        for opts in ([], ["--page", "1"]):
            pdf = root / "word.pdf"
            subprocess.run([cli, "export", book, pdf, "--target", "160x400",
                            "--format", "pdf", *opts], check=True)
            with fitz.open(pdf) as doc:
                lines = [w for w in doc[0].get_text("words") if w[4] not in ("Test", "1")]
                assert len(lines) >= 2 and not lines[0][4].endswith("-"), lines
                assert "".join(w[4] for w in lines) == word + "well-known", lines
                # Text tracing sees the painted glyphs before ActualText substitution.
                painted = [c[0] for span in doc[0].get_texttrace() for c in span["chars"]]
                assert painted.count(ord("-")) >= 2, painted
                assert all(43.9 <= w[0] and w[2] <= 116.1 for w in lines), lines

            if pdfium is not None:
                with pdfium.PdfDocument(str(pdf)) as doc:
                    copied = doc[0].get_textpage().get_text_bounded()
                    assert word + "well-known" in "".join(copied.split()), repr(copied)

# Measure fractional leading in the exported PDF, also for shaped text.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    source, sheet = root / "leading.md", root / "leading.scss"
    source.write_text("@article\n# Test\n" + "measured " * 48, encoding="utf8")
    sheet.write_text("@page test {size:180pt 640pt; margin:24pt; column-count:1; font-size:12pt;}"
                     "document {line-height:1.2;} p {font-size:9pt;}", encoding="utf8")
    for args in ([], ["--font", fonts / "NotoSerif.ttf"]):
        book = root / "leading.typs"
        subprocess.run([cli, "build", source, book, "--style", sheet, *args], check=True)
        for opts in ([], ["--page", "1"]):
            pdf = root / "leading.pdf"
            subprocess.run([cli, "export", book, pdf, "--target", "180x640",
                            "--format", "pdf", *opts], check=True)
            with fitz.open(pdf) as doc:
                ys = sorted({span["origin"][1] for block in doc[0].get_text("dict")["blocks"]
                             for line in block["lines"] for span in line["spans"]
                             if "measured" in span["text"]})
                assert len(ys) > 10, ys
                assert all(abs(y - ys[0] - i * 10.8) <= .5 for i, y in enumerate(ys)), ys

# A conditional combined face must survive subsetting before the target is known.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    source, sheet = root / "face.md", root / "face.scss"
    source.write_text("@article\n# Title\nConditional emphasis", encoding="utf8")
    sheet.write_text("@page small {size:240pt 400pt; margin:24pt; column-count:1; font-size:10pt;}"
                     "@page wide {size:440pt 400pt; margin:24pt; column-count:1; font-size:10pt;}"
                     "h1 {font-weight:normal;}"
                     "@media(max-width:300pt){p {font-weight:bold;font-style:italic;}}",
                     encoding="utf8")
    for explicit in (False, True):
        book = root / "face.typs"
        args = ["--font-bold-italic", fonts / "NotoSerifItalic.ttf"] if explicit else []
        subprocess.run([cli, "build", source, book, "--style", sheet,
                        "--font", fonts / "NotoSerif.ttf", *args], check=True)
        for size in ("240x400", "440x400"):
            for opts in ([], ["--page", "1"]):
                pdf = root / "face.pdf"
                subprocess.run([cli, "export", book, pdf, "--target", size,
                                "--format", "pdf", *opts], check=True)
                with fitz.open(pdf) as doc:
                    page = doc[0]
                    assert "Conditional emphasis" in page.get_text()
                    stream = page.read_contents()
                    combined = size == "240x400"
                    assert (b"2 Tr" in stream) == (combined and not explicit), stream[:500]
                    assert (b"1 0 0.2 1" in stream) == (combined and not explicit)
                    assert (b"/U1 " in stream) == (combined and explicit)

# The second column must give one line back to the final page (6 + 5 + 3).
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    source, sheet = root / "columns.md", root / "columns.scss"
    labels = [f"1234567890{i:02}" for i in range(14)]
    source.write_text(" ".join(labels), encoding="utf8")
    sheet.write_text("@page narrow {size:216pt 136pt; margin:20pt; column-count:2; font-size:10pt;}"
                     "p {widows:3; orphans:2; line-height:16pt; margin-top:0;}", encoding="utf8")
    for args in ([], ["--font", fonts / "NotoSerif.ttf"]):
        book = root / "columns.typs"
        subprocess.run([cli, "build", source, book, "--style", sheet, *args], check=True)
        for opts in ([], ["--page", "1"], ["--page", "2"]):
            pdf = root / "columns.pdf"
            subprocess.run([cli, "export", book, pdf, "--target", "216x136",
                            "--format", "pdf", *opts], check=True)
            with fitz.open(pdf) as doc:
                assert len(doc) == (1 if opts else 2)
                for i, page in enumerate(doc):
                    number = int(opts[-1]) if opts else i + 1
                    words = [w for w in page.get_text("words") if w[4] in labels]
                    expected = labels[:11] if number == 1 else labels[11:]
                    assert [w[4] for w in words] == expected, words
                    if number == 1:
                        assert sum(w[0] < 108 for w in words) == 6


# Shaped labels and mixed formula cells must reserve space before pagination.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    source = root / "mixed.md"
    source.write_text(r"""@import tables
@article
# Readings
@table #values Observations
  widths: 8*,auto,auto
  Series | Name | Reading
  $x$ | Mikrogröße | échelle $x_1$
  $y$ | Température | $y_2$
""", encoding="utf8")
    for name in ("ieee", "acm"):
        book = root / "mixed.typs"
        subprocess.run([cli, "build", source, book, "--style", examples / (name + ".scss"),
                        "--font", fonts / "NotoSerif.ttf"], check=True)
        for target in ("612x792", "280x540"):
            for args in ([], ["--page", "1"]):
                pdf = root / "mixed.pdf"
                subprocess.run([cli, "export", book, pdf, "--target", target,
                                "--format", "pdf", *args], check=True)
                with fitz.open(pdf) as doc:
                    words = [w[4] for w in doc[0].get_text("words")]
                    for label in ("Mikrogröße", "Température", "échelle"):
                        assert label in words, (name, target, words)
                    if not args:
                        expected = doc[0].get_pixmap().digest
                    else:
                        assert doc[0].get_pixmap().digest == expected


# The uncertainty marker, rather than the right edge, is the alignment axis.
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    manuscript = (examples / "mean-error.md").read_text(encoding="utf8")
    source = root / "readings.md"
    book, pdf = root / "readings.typs", root / "readings.pdf"
    for marker, options in (("±", ["--font", fonts / "NotoSerif.ttf"]), ("+/-", [])):
        source.write_text(manuscript.replace("±", marker), encoding="utf8")
        for name in ("ieee", "acm"):
            subprocess.run([cli, "build", source, book, "--style", examples / (name + ".scss"),
                            *options], check=True)
            for target in ("612x792", "280x540"):
                for args in ([], ["--page", "1"]):
                    subprocess.run([cli, "export", book, pdf, "--target", target,
                                    "--format", "pdf", *args], check=True)
                    with fitz.open(pdf) as doc:
                        words = doc[0].get_text("words")
                        starts = [w[0] for w in words if w[4] == "Serial"]
                        assert starts
                        axes = sorted(w[0] - max(x for x in starts if x < w[0])
                                      for w in words if w[4] == marker)
                        assert len(axes) == 6, (target, name, words)
                        assert axes[2]-axes[0] < 1 and axes[5]-axes[3] < 1, axes
                        assert axes[3]-axes[2] > 20
                        assert all(any(w[4] == value for w in words)
                                   for value in ("0.012", "142.8", "1.0", "7.035"))
                        if not args:
                            expected = doc[0].get_pixmap().digest
                        else:
                            assert doc[0].get_pixmap().digest == expected

    book = Path(tmp) / "bidi.typs"
    subprocess.run([cli, "build", examples / "bidi-math.md", book,
                    "--font", fonts / "NotoSerif.ttf", "--font", fonts / "NotoSansHebrew.ttf",
                    "--font", fonts / "NotoSansArabic.ttf"], check=True)
    for target in ("612x792", "280x540"):
        for options in ([], ["--page", "1"]):
            subprocess.run([cli, "export", book, pdf, "--target", target,
                            "--format", "pdf", *options], check=True)
            with fitz.open(pdf) as doc:
                text = " ".join(doc[0].get_text().split())
                assert "שלום x^2 ו y+1" in text, text
                assert "مرحبا a+b و c-d" in text, text
                assert "Compare שלום u_1 with مرحبا v_2" in text, text
                if not options:
                    expected = doc[0].get_pixmap().digest
                else:
                    assert doc[0].get_pixmap().digest == expected

            if pdfium is not None:
                with pdfium.PdfDocument(str(pdf)) as doc:
                    extracted = " ".join(doc[0].get_textpage().get_text_bounded().split())
                    assert extracted == text, (target, extracted, text)

# A point of spacing remains one point with an embedded font at any size.
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    source, style, book, pdf = [root / ("tracking." + ext) for ext in ("md", "scss", "typs", "pdf")]
    source.write_text("@article\n# Test\nMMMMM\n\nMMMMM\n")
    style.write_text("@page {size:letter;margin:54pt;font-size:12pt;column-count:1;}"
                     "p{font-size:16pt;} p:nth-of-type(2){letter-spacing:1pt;}")
    subprocess.run([cli, "build", source, book, "--style", style,
                    "--font", fonts / "NotoSerif.ttf"], check=True)
    subprocess.run([cli, "export", book, pdf, "--target", "612x792", "--format", "pdf"], check=True)
    with fitz.open(pdf) as doc:
        widths = [word[2] - word[0] for word in doc[0].get_text("words") if word[4] == "MMMMM"]
        assert len(widths) == 2 and abs(widths[1] - widths[0] - 4) < .1, widths

# Pretty justification may tighten the five spaces enough to keep the last
# word on this line. A narrower measure must still force a break.
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    source, style, book, pdf = [root / ("spacing." + ext) for ext in ("md", "scss", "typs", "pdf")]
    source.write_text("@article\n# Test\none two three four five six\n")
    style.write_text("@page wide {size:248pt 400pt;margin:50pt;column-count:1;font-size:12pt;}"
                     "@page narrow {size:232pt 400pt;margin:50pt;column-count:1;font-size:12pt;}"
                     "p{text-align:justify;text-wrap:pretty;}")
    subprocess.run([cli, "build", source, book, "--style", style,
                    "--font", fonts / "NotoSerif.ttf"], check=True)
    for width, expected in [(248, 1), (232, 2)]:
        subprocess.run([cli, "export", book, pdf, "--target", f"{width}x400", "--format", "pdf"],
                       check=True)
        with fitz.open(pdf) as doc:
            words = [w for w in doc[0].get_text("words") if w[4] not in ("Test", "1")]
            assert [w[4] for w in words] == "one two three four five six".split(), words
            assert len({round(w[1]) for w in words}) == expected, words
            assert max(w[2] for w in words) <= width - 49.8, words
