from http.client import HTTPConnection
from pathlib import Path
from urllib.parse import urlsplit
import subprocess
import sys
import tempfile

cli = Path(sys.argv[1]).resolve()


def preview(project, *options):
    server = subprocess.Popen([cli, "preview", project, *options],
                              stdout=subprocess.PIPE, text=True)
    try:
        url = urlsplit(server.stdout.readline().strip())
        assert url.hostname == "127.0.0.1" and url.port
        conn = HTTPConnection(url.hostname, url.port, timeout=15)
        try:
            conn.request("GET", "/state", headers={"X-TyPiSet": "preview"})
            state = conn.getresponse()
            assert state.status == 200 and state.read() == b""
            conn.request("GET", "/preview.pdf")
            pdf = conn.getresponse()
            assert pdf.status == 200
            return pdf.read()
        finally:
            conn.close()
    finally:
        server.terminate()
        server.wait(timeout=5)


with tempfile.TemporaryDirectory() as temp:
    root = Path(temp)
    listing = subprocess.check_output([cli, "init", "--list"], cwd=root, text=True)
    templates = [line.split()[0] for line in listing.splitlines()]
    assert {"article", "textbook", "ieee", "acm"} <= set(templates)
    help_text = subprocess.check_output([cli, "init", "--help"], cwd=root, text=True)
    assert "typiset preview my-article" in help_text
    assert not list(root.iterdir())
    assert subprocess.run([cli, "preview", root], timeout=10).returncode != 0
    for name in templates:
        project = root / ("paper with spaces " + name)
        subprocess.run([cli, "init", name, project], check=True)
        guide = (project / "README.md").read_text(encoding="utf8")
        assert "typiset preview ." in guide
        conference = name in ("ieee", "acm")
        assert (project / "review.js").exists() == conference
        assert (project / "_conference.scss").exists() == conference
        subprocess.run([cli, "build", "paper.md", "paper.typs", "--style", "paper.scss"],
                       cwd=project, check=True)
        for target in ("595x842", "280x540"):
            subprocess.run([cli, "export", "paper.typs", "out.pdf", "--target", target,
                            "--format", "pdf"], cwd=project, check=True)
            expected = (project / "out.pdf").read_bytes()
            assert expected.startswith(b"%PDF-")
            options = [] if target == "595x842" else ["--target", target]
            assert preview(project, *options) == expected
        if name == "article":
            (project / "paper.scss").rename(project / "custom.scss")
            assert preview(project, "--style", project / "custom.scss",
                           "--target", "280x540") == expected
        license_text = Path(__file__).resolve().parents[1] / "examples" / "LICENSE"
        assert (project / "LICENSE.template").read_text(encoding="utf8") == license_text.read_text(encoding="utf8")
        assert not (project / "LICENSE").exists()
        if not conference:
            original = (project / "paper.md").read_bytes()
            assert subprocess.run([cli, "init", name, project]).returncode != 0
            assert (project / "paper.md").read_bytes() == original
            continue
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
