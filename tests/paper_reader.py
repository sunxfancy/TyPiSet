"""Compare a standalone reader with the full compiler's conference proofs."""
from pathlib import Path
import subprocess
import sys
import tempfile

reader, build = (Path(arg).resolve() for arg in sys.argv[1:])
checker = Path(__file__).with_name("conference_pdf.py")
proofs = 0
with tempfile.TemporaryDirectory() as temp:
    for paper in ("ieee", "acm"):
        for review in (False, True):
            stem = paper + ("-review" if review else "")
            sizes = ["612x792"]
            if not review:
                sizes.extend(["595x842", "280x540"])
            if paper == "acm":
                sizes.append("540x720")
            book = build / (stem + ".typs")
            for size in sizes:
                name = f"{stem}-{size}.pdf"
                expected = build / name
                actual = Path(temp) / name
                subprocess.run([reader, "export", book, actual, "--target", size,
                                "--format", "pdf"], check=True)
                if expected.read_bytes() != actual.read_bytes():
                    raise AssertionError(f"Reader output differs from compiler proof {name}")
                # Also exercise direct page loading against the checked full PDF.
                subprocess.run([sys.executable, checker, expected, size, reader, book], check=True)
                proofs += 1
print(f"Verified {proofs} conference PDFs and their indexed pages")
