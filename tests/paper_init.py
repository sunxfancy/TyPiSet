from pathlib import Path
import subprocess
import sys
import tempfile

cli = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    for name in ("ieee", "acm"):
        project = root / ("paper with spaces " + name)
        subprocess.run([cli, "init", name, project], check=True)
        assert (project / 'review.js').read_text(encoding='utf8')
        license_text = Path(__file__).resolve().parents[1] / "examples" / "LICENSE"
        assert (project / "LICENSE.template").read_text(encoding="utf8") == license_text.read_text(encoding="utf8")
        assert not (project / "LICENSE").exists()
        for variant in ("author", "review"):
            options = ["--script", "review.js", "--line-numbers", "page"] if variant == "review" else []
            subprocess.run([cli, "build", "paper.md", "paper.typs", "--style", "paper.scss",
                            *options], cwd=project, check=True)
            subprocess.run([cli, "export", "paper.typs", "paper.pdf", "--target", "612x792",
                            "--format", "pdf"], cwd=project, check=True)
            assert (project / "paper.pdf").read_bytes().startswith(b"%PDF-")
        manuscript = project / "paper.md"
        # Use the embedded script outside the source checkout. A literal
        # heading in a listing must not hide the following linked paragraph.
        manuscript.write_bytes(b"@import listings\r\n@article\r\n# Test\r\n@author Private\r\n"
                               b"## Main\r\nSee [#listing] and [#after] and [#acknowledgments].\r\n"
                               b":::code #listing Example\r\n## Fake {#acknowledgments}\r\n:::\r\n"
                               b"## Private {#acknowledgments}\r\n### Contributors\r\n"
                               b":::code Example\r\n## Literal\r\n:::\r\n"
                               b"@mustBeRemoved\r\n## More {#after}\r\nEnd.\r\n")
        subprocess.run([cli, "build", "paper.md", "check.typs", "--style", "paper.scss",
                        "--script", "review.js"], cwd=project, check=True)
        manuscript.write_text("unpublished", encoding="utf8")
        assert subprocess.run([cli, "init", name, project]).returncode != 0
        assert manuscript.read_text(encoding="utf8") == "unpublished"
    assert subprocess.run([cli, "init", "unknown", root / "invalid"]).returncode != 0
    assert not (root / "invalid").exists()
