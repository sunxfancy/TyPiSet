from pathlib import Path
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)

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
