"""Check paragraph positions after native SCSS expansion."""
import sys
import subprocess
import tempfile
from pathlib import Path

try:
    import fitz
except ImportError:
    sys.exit(77)


# Check exported coordinates after native SCSS expansion, not just CSS fields.
cli = sys.argv[1]
for ieee in (True, False):
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp) / "indent.md"
        output = source.with_suffix(".pdf")
        book = source.with_suffix(".typs")
        style = Path(__file__).resolve().parents[1] / "examples" / ("ieee.scss" if ieee else "acm.scss")
        source.write_text("""@import tables
@article
# Indentation

## Introduction

Opening paragraph.

## Data

@table #sample Counts
  Name|Rank
  A|1

Tabulated results.

## Model

$$x+y=z$$

Computed results.
""", encoding="utf8")
        subprocess.run([cli, "build", source, book, "--style", style], check=True)
        subprocess.run([cli, "export", book, output, "--target", "280x540", "--format", "pdf"], check=True)
        with fitz.open(output) as sample:
            positions = {w[4]: w[0] for page in sample for w in page.get_text("words")}
            assert abs(positions["Opening"] - 18) < 0.1, positions
            for word in ("Tabulated", "Computed"):
                assert abs(positions[word] - (28 if ieee else 27)) < 0.1, positions
