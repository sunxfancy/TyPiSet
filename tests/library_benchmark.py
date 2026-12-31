"""Run after CTest, from the project root. Validate real queries and measure library I/O."""
from pathlib import Path
import argparse
import platform
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("compiler", type=Path)
parser.add_argument("bench", type=Path)
parser.add_argument("--large", action="store_true")
args = parser.parse_args()
print(platform.platform(), platform.machine(), flush=True)
run = subprocess.check_output
with tempfile.TemporaryDirectory() as temp:
    books = sorted(Path("build").glob("*.typs"))
    # Restrict inputs to the known fixtures even in a nonempty local build tree.
    books = [b for b in books if b.stem in {
        "paper", "engineering", "acm", "ieee", "math", "scripts", "chinese",
        "citations", "flow", "grid", "figures", "outlines", "proofs", "steps", "ions"}]
    if len(books) < 3:
        raise RuntimeError("run CTest first to generate example publications")
    merged = Path(temp) / "examples.typs"
    run([args.compiler, "merge", merged, *books])
    terms = ["the", "a", "document", "中", "zzz-no-match"]
    for term in terms:
        def hits(book):
            return run([args.compiler, "search", book, term]).splitlines()
        expected = list(dict.fromkeys(row for b in books for row in hits(b)))
        if hits(merged) != expected:
            raise RuntimeError(f"search order or contents changed for {term}")
    subprocess.run([args.bench, merged, *terms], check=True)
subprocess.run([args.bench, *(["--large"] if args.large else [])], check=True)
if platform.system() != "Windows":
    import resource
    print("peak_child_rss_bytes", resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss *
          (1 if platform.system() == "Darwin" else 1024))
