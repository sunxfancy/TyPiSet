"""Compare named and review builds with styled publication credits."""
import sys
import subprocess
import tempfile
from pathlib import Path

try:
    import fitz
except ImportError:
    sys.exit(77)

cli = Path(sys.argv[1]).resolve()
script = Path(__file__).resolve().parents[1] / "examples" / "review.js"
with tempfile.TemporaryDirectory() as tmp:
    source = Path(tmp) / "styled.md"
    book = source.with_suffix(".typs")
    pdf = source.with_suffix(".pdf")
    source.write_text("""@article
@page 612 792 45 2 10
# Test
@author [PrivateName](https://orcid.org/0000-0002-1825-0097)
@affiliation PrivateLab

<concepts class="ccs">KeepConcepts</concepts>

<publication class="credit">PrivateName</publication>

<publication class="credit">
PrivateLab [profile](https://github.com/private)
</publication>

## KeepHeading

KeepBody

$$x=1$$ % author note

## Grants {#acknowledgments}
PrivateGrant
""", encoding="utf8")
    subprocess.run([cli, "build", source, book], check=True)
    subprocess.run([cli, "export", book, pdf, "--target", "612x792", "--format", "pdf"], check=True)
    orcid = "https://orcid.org/0000-0002-1825-0097"
    with fitz.open(pdf) as named:
        assert named.metadata["author"] == "PrivateName", named.metadata
        assert any(link.get("uri") == orcid for link in named[0].get_links())
        assert "PrivateName" in named[0].get_text()
        assert any(link.get("uri") == "https://github.com/private" for link in named[0].get_links())
    subprocess.run([cli, "export", book, pdf, "--target", "612x792", "--format", "pdf",
                    "--page", "1"], check=True)
    with fitz.open(pdf) as single:
        assert any(link.get("uri") == orcid for link in single[0].get_links())
    subprocess.run([cli, "build", source, book, "--script", script], check=True)
    subprocess.run([cli, "export", book, pdf, "--target", "612x792", "--format", "pdf"], check=True)
    with fitz.open(pdf) as styled:
        text = " ".join(p.get_text() for p in styled)
        assert all(word in text for word in ("KeepConcepts", "KeepHeading", "KeepBody"))
        assert styled.metadata["author"] == "Anonymous Author(s)"
        surfaces = [text, styled.get_xml_metadata(), styled.metadata, styled.get_toc(),
                    [link for p in styled for link in p.get_links()]]
        assert "orcid.org" not in str(surfaces)
        assert "private" not in str(surfaces).lower(), surfaces
