"""Export native conference samples and check their embedded fonts and page indexes."""
import argparse
from contextlib import closing
import hashlib
from pathlib import Path
import subprocess
import tempfile

import fitz

SAMPLES = {
    "rule-spacing": "rules", "merged-cells": "", "continued-table": "",
    "panel-grid": "weighted", "title-links": "", "polarity": "", "release-plan": "",
    "nested-calls": "", "bus-timing": "", "discontinuities": "", "log-scatter": "",
    "scatter": "", "paper": "",
}


def verify_pdf(path, count):
    import pikepdf
    import pypdfium2 as pdfium

    with pikepdf.Pdf.open(path, attempt_recovery=False) as doc:
        problems = doc.check_pdf_syntax()
        if problems or len(doc.pages) != count:
            raise ValueError(f"Invalid PDF structure in {path}: {problems}")
    results = []
    with pdfium.PdfDocument(str(path)) as doc:
        if len(doc) != count:
            raise ValueError(f"PDFium page count mismatch in {path}")
        for index in range(count):
            with closing(doc[index]) as page, closing(page.get_textpage()) as textpage:
                text = textpage.get_text_bounded()
                if not text.strip() or any(ord(c) < 32 and c not in "\t\r\n" for c in text):
                    raise ValueError(f"Invalid PDFium text in {path} on page {index + 1}")
                with closing(page.render()) as bitmap:
                    results.append((text, hashlib.sha256(bytes(bitmap.buffer)).digest()))
    return results


def check_page(page):
    if not page.get_text().strip():
        raise ValueError(f"Page {page.number + 1} has no extractable text")
    if not any(span["type"] in (0, 1) and span["opacity"] > 0 and span["chars"]
               for span in page.get_texttrace()):
        raise ValueError(f"Page {page.number + 1} has no painted text")
    faces = page.get_fonts()
    if not faces or any(not page.parent.extract_font(face[0])[3] for face in faces):
        raise ValueError(f"Page {page.number + 1} has missing or unembedded fonts")
    return page.get_pixmap().digest


def export(args, source, venue, temp):
    name = venue if source == "paper" else source
    suffix = SAMPLES[source]
    style = venue + ("-" + suffix if suffix else "")
    book = temp / "sample.typs"
    subprocess.run([args.cli, "build", args.examples / (name + ".md"), book,
                    "--style", args.examples / (style + ".scss"),
                    "--font", args.font, "--font-italic", args.italic], check=True)
    for size in ("612x792", "280x540"):
        output = args.output / f"{venue}-{source}-{size}.pdf"
        single = temp / "single.pdf"
        command = [args.reader or args.cli, "export", book]
        options = ["--target", size, "--format", "pdf"]
        subprocess.run([*command, output, *options], check=True)
        with fitz.open(output) as doc:
            if not len(doc) or doc.is_repaired:
                raise ValueError(f"Invalid PDF {output}")
            checks = verify_pdf(output, len(doc)) if args.strict_pdf else None
            links = [link for page in doc for link in page.get_links()
                     if link["kind"] == fitz.LINK_GOTO]
            if not links or any(not 0 <= link["page"] < len(doc) for link in links):
                raise ValueError(f"Missing or invalid internal destination in {output}")
            for page in doc:
                expected = check_page(page)
                if source == "rule-spacing" and not page.number:
                    text = " ".join(page.get_text().split())
                    if "r=x-y" not in text or "Offset x-y" not in text:
                        raise ValueError(f"Missing display or table formula in {output}")
                subprocess.run([*command, single, *options, "--page", str(page.number + 1)],
                               check=True, stdout=subprocess.DEVNULL)
                if checks and verify_pdf(single, 1)[0] != checks[page.number]:
                    raise ValueError(f"PDFium mismatch in {output} on page {page.number + 1}")
                with fitz.open(single) as part:
                    if (part.is_repaired or len(part) != 1 or check_page(part[0]) != expected
                            or part[0].get_text() != page.get_text()):
                        raise ValueError(f"Page mismatch in {output} on page {page.number + 1}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("cli", "examples", "font", "italic", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--reader", type=Path)
    parser.add_argument("--strict-pdf", action="store_true",
                        help="Also validate structure with pikepdf and compare PDFium text and pixels")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        for source in SAMPLES:
            for venue in ("ieee", "acm"):
                print(venue, source, flush=True)
                export(args, source, venue, Path(folder))


if __name__ == "__main__":
    main()
