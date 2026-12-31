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

with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "statement.md"
    output = source.with_suffix(".pdf")
    book = source.with_suffix(".typs")
    style = source.with_suffix(".scss")
    style.write_text("""lemma > heading, proof > heading {
        typiset-run-in: auto; font-weight: bold;
    }""")
    source.write_text("""@article
@set lemma scope=document counter=lemma
# Statements

## First

@lemma #fact $x$-case
  Distinct objects $y$ exist.

@proof !Proof of [#fact]
  Consider two objects.
""")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    subprocess.run([cli, "export", book, output, "--target", "595x842", "--format", "pdf"], check=True)
    with fitz.open(output) as sample:
        words = {w[4]: w for w in sample[0].get_text("words")}
        for title, body in [("Lemma", "Distinct"), ("Proof", "Consider")]:
            assert abs(words[title][1] - words[body][1]) < 2, words
            assert words[title][0] < words[body][0], words

with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "runin.md"
    output = source.with_suffix(".pdf")
    book = source.with_suffix(".typs")
    style = source.with_suffix(".scss")
    style.write_text("h2 { typiset-run-in: auto; text-indent: 10pt; typiset-numbering: none; }")
    source.write_text("@article\n@page 400 600 30 1 10\n# Example\n\n## Label\n\nBody text.")
    subprocess.run([cli, "build", source, book, "--style", style], check=True)
    subprocess.run([cli, "export", book, output, "--target", "400x600", "--format", "pdf"], check=True)
    with fitz.open(output) as sample:
        label = next(w for w in sample[0].get_text("words") if w[4].startswith("Label"))
        assert abs(label[0] - 40) < .1, label

# Dedented prose must not consume an equation number in a nested alignment.
with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "nested.md"
    book = source.with_suffix(".typs")
    output = source.with_suffix(".pdf")
    source.write_text(r"""@import align
@article
# Nested displays

@example
  Examples follow.

  @align
    x &= 1
    - y &= 2
  - Next item
  - Final item

@align
  z &= 3
""")
    subprocess.run([cli, "build", source, book], check=True)
    subprocess.run([cli, "export", book, output, "--target", "595x842", "--format", "pdf"], check=True)
    with fitz.open(output) as sample:
        text = sample[0].get_text()
        assert "(3)" in text and "(4)" not in text, text
        words = {w[4]: w for w in sample[0].get_text("words")}
        assert words["Next"][1] < words["Final"][1], text
