"""Check warnings against the final page breaks of a fixed-pitch document."""
from pathlib import Path
import subprocess
import sys
import tempfile

cli = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    md, book, pdf = (root / f"sample.{ext}" for ext in ("md", "typs", "pdf"))

    def check(text, expected, target="120x120", css=""):
        md.write_text(text + "\n", encoding="utf8")
        args = [cli, "build", md, book]
        if css:
            sheet = root / "sample.scss"
            sheet.write_text("p {" + css + "}", encoding="utf8")
            args.extend(["--style", sheet])
        subprocess.run(args, check=True)
        result = subprocess.run([cli, "export", book, pdf, "--target", target,
                                 "--format", "pdf"], check=True, capture_output=True, text=True)
        assert pdf.read_bytes().startswith(b"%PDF")
        warnings = [line.split(" (x=")[0] for line in result.stderr.splitlines()
                    if "warning:" in line]
        assert warnings == ["typiset: warning: " + item for item in expected], result.stderr

    check("$$\n\\sqrt{" + "abcdef" * 10 + "}\n$$", ["small-math on page 1"])
    row = "one two three "
    check(row * 6 + "end", ["widow on page 2", "runt on page 2"])
    check((row * 4).strip() + "\n\n" + row * 3, ["orphan on page 1"])
    check(row + "two words", ["runt on page 1"])
    check("Short.\n\n" + row * 3, [])
    check("@page 236 120 10 2 12\n\n" + row * 6 + "end",
          ["widow on page 1", "runt on page 1"], "236x120")
    check("@article\n# Paper\n\nThis is a simple test of the paragraph layout with a small end.",
          ["runt on page 1"], "160x240")

    article = "@article\n# Paper\n\nThis is a simple test of the paragraph layout with a small end."
    check(article, [], "160x240", "text-wrap: pretty;")
    check(article, [], "160x240", "text-wrap: pretty; min-last-line: 50%;")
    check(article, ["runt on page 1"], "160x240", "min-last-line: 100%;")
    # The percentage and margin lengths must survive distinct style records.
    check(article, ["runt on page 1"], "160x240",
          "min-last-line: 100%; min-margin-top: 2pt; max-margin-top: 8pt; "
          "min-margin-bottom: 3pt; max-margin-bottom: 9pt;")
    check("@article\n# Paper\n\nShort.", [], "160x240", "min-last-line: 100%;")
    check("@article\n# Paper\n\nabcdefghijklmno abcdefghijklmno", ["runt on page 1"],
          "160x240", "text-wrap: pretty;")
    for value in ("-1%", "101%", "20pt", "20"):
        sheet = root / "sample.scss"
        sheet.write_text("p { min-last-line: " + value + "; }", encoding="utf8")
        result = subprocess.run([cli, "build", md, book, "--style", sheet], capture_output=True)
        assert result.returncode != 0, value
