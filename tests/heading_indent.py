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

Computed results.[^sample]

[^sample]: """ + "measurement " * 20 + ".", encoding="utf8")
        subprocess.run([cli, "build", source, book, "--style", style], check=True)
        subprocess.run([cli, "export", book, output, "--target", "280x540", "--format", "pdf"], check=True)
        with fitz.open(output) as sample:
            positions = {w[4]: w[0] for page in sample for w in page.get_text("words")}
            assert abs(positions["Opening"] - 18) < 0.1, positions
            for word in ("Tabulated", "Computed"):
                assert abs(positions[word] - (28 if ieee else 27)) < 0.1, positions

            note_lines = [line for page in sample
                          for block in page.get_text("dict", flags=0)["blocks"]
                          for line in block.get("lines", [])
                          if any("measurement" in span["text"].lower() for span in line["spans"])]
            assert len(note_lines) >= 3
            for i, line in enumerate(note_lines):
                assert abs(line["bbox"][0] - (18 if i == 0 else 30)) < 0.1, line
