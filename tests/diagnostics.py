"""Exercise CLI diagnostics without depending on localized OS error messages."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile


def failure(*args, status=1):
    result = subprocess.run([sys.argv[1], "--diagnostics=json", *args], capture_output=True)
    assert result.returncode == status, result
    assert not result.stdout, result
    return json.loads(result.stderr)


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    source = root / "稿件.md"
    output = root / "document.typs"
    assert failure("unknown", status=2)["code"] == "argument"
    missing = failure("build", source, output)
    assert missing["code"] == "io" and missing["source"] == str(source), missing
    source.write_bytes("one\r\n中\x01".encode())
    assert failure("build", source, output) == {
        "code": "source",
        "severity": "error",
        "suggestion": "Remove the control character or replace it with a space.",
        "message": "reserved input character",
        "source": str(source),
        "line": 2,
        "column": 2,
        "byte_offset": 8,
    }
    assert not output.exists()
    source.write_bytes(b"Title\n@article\n")
    syntax = failure("build", source, output)
    assert syntax["code"] == "source" and syntax["line"] == 2, syntax
    assert syntax["message"] == "misplaced @article", syntax
    assert syntax["source"] == str(source), syntax
    source.write_bytes(b"\xff")
    invalid = failure("build", source, output)
    assert invalid["code"] == "encoding" and invalid["byte_offset"] == 0, invalid
    source.write_text("Hello", encoding="utf-8")
    for budget in ("0", "-1", "513"):
        invalid = failure("build", source, output, "--math-budget-mib", budget)
        assert invalid["code"] == "argument" and "math budget" in invalid["message"], invalid
    script = root / "build.js"
    script.write_text(r"""throw new Error('a "quote"\nnext')""", encoding="utf-8")
    error = failure("build", source, output, "--script", script)
    assert error["code"] == "script" and 'a "quote"\nnext' in error["message"], error
    assert error["source"] == str(script), error
    write = failure("build", source, root / "absent" / "doc.typs")
    assert write["code"] == "io" and "doc.typs" in write["source"], write
    output.write_bytes(b"unchanged")
    source.write_bytes(b"a\x01\nb\x02")
    errors = failure("build", source, output)
    assert [e["line"] for e in errors] == [1, 2], errors
    assert all(e["severity"] == "error" and e["suggestion"] for e in errors)
    assert output.read_bytes() == b"unchanged"
    source.write_bytes(b"# Title\n\n### Section\n\nText.")
    warning = failure("build", source, output, status=0)
    assert warning["severity"] == "warning" and warning["suggestion"], warning
    assert output.read_bytes().startswith(b"TYPS")
