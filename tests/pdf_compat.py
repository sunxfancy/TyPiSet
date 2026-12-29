"""Open paper exports without recovery and exercise a separate PDF renderer."""
import sys
from pathlib import Path

try:
    import pikepdf
    import pypdfium2 as pdfium
except ImportError:
    sys.exit(77)


def verify(path):
    with pikepdf.open(path, attempt_recovery=False) as doc:
        warnings = doc.check_pdf_syntax()
        assert not warnings, (path, warnings)
        sizes = [tuple(map(float, page.MediaBox[2:])) for page in doc.pages]
        assert sizes and not doc.is_encrypted
    with pdfium.PdfDocument(path) as pdf:
        assert len(pdf) == len(sizes)
        contents = []
        for page, size in zip(pdf, sizes):
            assert all(abs(a - b) < .001 for a, b in zip(page.get_size(), size)), path
            text = page.get_textpage()
            contents.append(text.get_text_bounded())
            text.close()
            bitmap = page.render(scale=1, grayscale=True)
            assert min(bitmap.buffer) < 128, (path, "blank page")
            bitmap.close()
            page.close()
        body = " ".join(contents).lower()
        assert "abstract" in body and "references" in body, path


for filename in sys.argv[1:]:
    verify(Path(filename))
