"""Offline round trip through a library, a pinned view, a new book and another library."""
from pathlib import Path
import subprocess
import sys
import tempfile

exe = Path(sys.argv[1]).resolve()
root = Path(__file__).resolve().parents[1]


def run(*args, fail=False):
    p = subprocess.run([exe, *args], capture_output=True)
    if bool(p.returncode) != fail:
        raise AssertionError((args, p.returncode, p.stderr))
    return p.stdout


with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    src = tmp / "sources"
    src.mkdir()
    for name in ("A", "B"):
        manuscript = src / (name + ".md")
        manuscript.write_text(f"# Intro\n\nselected from {name}.\n\nPrivate appendix.\n", encoding="utf8")
        run("build", manuscript, src / name, "--document-id", name, "--revision", "1", "--trace", "source")
    run("build", root / "examples/figures.md", src / "F", "--document-id", "F", "--revision", "1")
    lib = tmp / "library"
    run("merge", lib, src / "A", src / "B", src / "F", src / "A")
    src.rename(tmp / "removed")
    assert len(run("search", lib, "selected").splitlines()) == 2
    assert run("search", lib, "selected", "--shelf", "1").startswith(b"B\t")
    page = tmp / "trace.html"
    run("read", lib, "topic", "selected", "--target", "420x600", "--html", page, "--trace", "source")
    for filename in ["A.md", "B.md"]:
        assert filename in page.read_text(encoding="utf8")
    plan, pinned, book = tmp / "plan", tmp / "pinned", tmp / "book"
    plan.write_text('TYPLAN1\nitem a A "" block/2 0 1 pair ""\n'
                    'require unit B 1 block/2\nitem f F 1 block/4 0 1 "" ""\nafter a\n')
    run("pin", lib, plan, pinned, fail=True)
    run("pin", lib, plan, pinned, "A", "1")
    run("publish", lib, pinned, book, "course", "2")
    restored = tmp / "restored"
    run("extract-plan", book, restored)
    assert restored.read_bytes() == pinned.read_bytes()
    run("read-plan", lib, "topic", restored, "--target", "420x600", "--html", page)
    assert "selected" in page.read_text(encoding="utf8")
    before = book.read_bytes()
    plan.write_text("TYPLAN1\nitem bad")
    run("publish", lib, plan, book, "course", "2", fail=True)
    assert book.read_bytes() == before
    lib.rename(tmp / "removed-library")
    assert len(run("search", book, "selected").splitlines()) == 2
    assert not run("search", book, "private")
    assert run("search", book, "Central portion")  # linked figure included
    pdf = tmp / "book.pdf"
    run("export", book, pdf, "--target", "595x842", "--format", "pdf")
    assert b"/Subtype /Image" in pdf.read_bytes()
    run("read", book, "topic", "Central portion", "--target", "480x600", "--pdf", pdf)
    assert b"/Subtype /Image" in pdf.read_bytes()
    again = tmp / "again"
    run("merge", again, book, book)
    run("read", again, "topic", "selected", "--target", "420x600", "--html", page, "--trace", "source")
    html = page.read_text(encoding="utf8")
    assert "A.md" in html and "B.md" in html and 'data-origin="A @ 1 / block/2"' in html
    run("library", again, page)
    html = page.read_text(encoding="utf8")
    assert "<canvas " in html and "A.md" not in html and "Private appendix" not in html
    import re
    target = re.search(r'href="#(anchor-[^"]+)"', html)
    assert target and f'id="{target[1]}"' in html
