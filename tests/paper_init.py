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
        for variant in ("author", "review"):
            options = ["--script", "review.js", "--line-numbers", "page"] if variant == "review" else []
            subprocess.run([cli, "build", "paper.md", "paper.typs", "--style", "paper.scss",
                            *options], cwd=project, check=True)
            subprocess.run([cli, "export", "paper.typs", "paper.pdf", "--target", "612x792",
                            "--format", "pdf"], cwd=project, check=True)
            assert (project / "paper.pdf").read_bytes().startswith(b"%PDF-")
        manuscript = project / "paper.md"
        manuscript.write_text("unpublished", encoding="utf8")
        assert subprocess.run([cli, "init", name, project]).returncode != 0
        assert manuscript.read_text(encoding="utf8") == "unpublished"
    assert subprocess.run([cli, "init", "unknown", root / "invalid"]).returncode != 0
    assert not (root / "invalid").exists()
