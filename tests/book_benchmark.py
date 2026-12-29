"""Reproducible mixed-content seek benchmark. Requires PyMuPDF for verification."""
import argparse
import random
import re
import shutil
import subprocess
import tempfile
import time
from pathlib import Path

import fitz


def fixture(folder, blocks):
    shutil.copyfile(Path(__file__).resolve().parents[1] / "examples/profile.png",
                    folder / "profile.png")
    with (folder / "book.md").open("w", encoding="utf8", newline="\n") as out:
        out.write("@page 300 420 24 1 12\n")
        for i in range(blocks):
            if i % 100 == 0:
                out.write(f"## Section {i // 100 + 1}\n\n")
                out.write(f"| Row | Value |\n| --- | --- |\n| {i} | {i * 3} |\n\n")
            if i % 250 == 0:
                out.write(f"![Reference {i}](profile.png)\n\n")
            out.write(f"Block {i}. " + (
                "Each section measures the time to read a page of text with an index. " * 11
            ) + "\n\n")


def benchmark(folder, compiler, reader, blocks):
    def run(*args):
        result = subprocess.run(args, cwd=folder, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(result.stderr)
        return result

    fixture(folder, blocks)
    start = time.perf_counter()
    run(compiler, "build", "book.md", "book.typs")
    build = time.perf_counter() - start
    pages = int(run(reader, "indexes", "book.typs").stdout.split()[1])
    print(f"{blocks=} {pages=} bytes={(folder / 'book.typs').stat().st_size} build_s={build:.3f}", flush=True)
    if pages < 3000:
        raise ValueError("expected at least 3000 pages")

    def export(name, *extra):
        return run(reader, "export", "book.typs", name, "--target", "300x420", "--format", "pdf", *extra)

    def probe(number):
        start = time.perf_counter()
        res = export("single.pdf", "--page", str(number))
        ms = (time.perf_counter() - start) * 1000
        match = re.search(r"chunks=(\d+) bytes_read=(\d+) bytes_expanded=(\d+)", res.stderr)
        if not match or int(match[1]) != 2:
            raise RuntimeError(res.stderr)
        return ms, int(match[2]), int(match[3])

    # Each probe starts a new reader process. OS filesystem caches stay enabled.
    for number in (1, 2345, pages):
        samples = [probe(number) for _ in range(30)]
        print(f"page={number} p95_ms={sorted(samples)[28][0]:.2f} read={samples[0][1]} expanded={samples[0][2]}", flush=True)
    export("full.pdf")
    with fitz.open(folder / "full.pdf") as full:
        if len(full) != pages:
            raise ValueError("page count mismatch")
        rng = random.Random(15)
        selected = [1, 2345, pages, *rng.sample(range(1, pages+1), 100)]
        timings = []
        for number in selected:
            timings.append(probe(number)[0])
            with fitz.open(folder / "single.pdf") as one:
                expected = full[number-1]
                if (len(one) != 1 or one[0].get_text() != expected.get_text()
                        or one[0].get_pixmap().samples != expected.get_pixmap().samples):
                    raise ValueError(f"page {number} differs from sequential layout")
        print(f"random_p95_ms={sorted(timings[3:])[94]:.2f} 103 text and raster comparisons passed", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("compiler", type=Path)
    parser.add_argument("reader", type=Path)
    parser.add_argument("--blocks", type=int, default=5000)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        benchmark(Path(tmp), args.compiler.resolve(), args.reader.resolve(), args.blocks)
