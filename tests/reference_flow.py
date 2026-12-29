"""Exercise short and oversized bibliography entries in both paper templates."""
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    import fitz
except ImportError:
    sys.exit(77)


def manuscript(long_first):
    entries = []
    for i in range(36):
        detail = "A study of adaptive document layout and reproducible measurements. " * (2 + i % 3)
        entries.append(f"@ref r{i} Start{i} {detail}End{i}")
    entries.append("@ref long LargeStart " + "".join(f"Word{i:04d} " for i in range(1200)) + "LargeEnd")
    citations = " ".join(f"[@r{i}]" for i in range(36))
    if long_first:
        entries.insert(0, entries.pop())
        citations = "[@long] " + citations
    else:
        citations += " [@long]"
    return "\n".join(["@article", "# Bibliography layout", "See " + citations + ".", *entries])


def verify(path, book, target, long_first):
    width = int(target.split('x')[0])
    locations = {}
    samples = []
    with fitz.open(path) as pdf:
        for page in pdf:
            for x, _, _, _, word, *_ in page.get_text("words"):
                if word.lower() == "references":
                    locations["heading"] = (page.number, width == 612 and x >= width / 2)
                if word.startswith("Word"):
                    samples.append(word)
                if word.startswith(("Start", "End", "Large")):
                    assert word not in locations, (path, word)
                    locations[word] = (page.number, width == 612 and x >= width / 2)
        # Seek inside the long entry and verify both the continued lines and their indent.
        index = (locations["LargeStart"][0] + locations["LargeEnd"][0]) // 2
        extract = path.with_name("single.pdf")
        subprocess.run([sys.argv[1], "export", book, extract, "--target", target,
                        "--format", "pdf", "--page", str(index + 1)], check=True, timeout=30)
        with fitz.open(extract) as single:
            assert len(single) == 1
            assert single[0].get_text() == pdf[index].get_text(), path
            assert single[0].get_pixmap().digest == pdf[index].get_pixmap().digest, path
    assert locations["heading"] == locations["LargeStart" if long_first else "Start0"], path
    split = [i for i in range(36) if locations[f"Start{i}"] != locations[f"End{i}"]]
    assert not split, (path, split)
    assert locations["LargeStart"] != locations["LargeEnd"], path
    assert samples == [f"Word{i:04d}" for i in range(1200)], (path, len(samples))


with tempfile.TemporaryDirectory() as directory:
    source = Path(directory) / "references.md"
    for long_first in (False, True):
        source.write_text(manuscript(long_first), encoding="utf8")
        for venue in ("ieee", "acm"):
            style = Path(__file__).resolve().parents[1] / "examples" / (venue + ".scss")
            book = source.with_name(venue + ".typs")
            subprocess.run([sys.argv[1], "build", source, book, "--style", style], check=True)
            for target in ("612x792", "280x540"):
                proof = source.with_name(f"{venue}-{target}.pdf")
                subprocess.run([sys.argv[1], "export", book, proof, "--target", target,
                                "--format", "pdf"], check=True, timeout=30)
                verify(proof, book, target, long_first)
