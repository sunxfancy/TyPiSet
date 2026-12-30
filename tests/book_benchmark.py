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


def fixture(folder, blocks, dual):
    shutil.copyfile(Path(__file__).resolve().parents[1] / "examples/profile.png",
                    folder / "profile.png")
    with (folder / "book.md").open("w", encoding="utf8", newline="\n") as out:
        out.write("@page 300 420 24 1 12\n")
        if dual:
            out.write("@page 240 360 20 1 12\n")
        for i in range(blocks):
            if i % 100 == 0:
                out.write(f"## Section {i // 100 + 1}\n\n")
                out.write(f"| Row | Value |\n| --- | --- |\n| {i} | {i * 3} |\n\n")
            if i % 250 == 0:
                out.write(f"![Reference {i}](profile.png)\n\n")
            out.write(f"Block {i}. " + (
                "Each section measures the time to read a page of text with an index. " * 11
            ) + "\n\n")


def benchmark(folder, compiler, reader, blocks, dual, font, navigation):
    def run(*args):
        result = subprocess.run(args, cwd=folder, capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(result.stderr)
        return result

    fixture(folder, blocks, dual)
    start = time.perf_counter()
    run(compiler, "build", "book.md", "book.typs", *(["--font", font] if font else []))
    build = time.perf_counter() - start
    indexes = dict(line.split() for line in run(reader, "indexes", "book.typs").stdout.splitlines())
    print(f"{blocks=} bytes={(folder / 'book.typs').stat().st_size} build_s={build:.3f}", flush=True)
    targets = ["300x420", "240x360"] if dual else ["300x420"]
    if navigation:
        total = sum(map(int, indexes.values()))
        for budget in (0, 4 * 1024 * 1024):
            result = run(navigation, "book.typs", str(budget)).stdout.strip()
            print(result, flush=True)
            stats = dict(item.split("=") for item in result.split())
            hits = int(stats["hits"])
            if int(stats["pages"]) != total or hits != (total if budget else 0):
                raise ValueError("unexpected page cache behavior")
            if int(stats["chunks"]) != 1 + int(bool(font)) + 2 * total - hits:
                raise ValueError("unexpected number of chunk reads")
    for target in targets:
        pages = int(indexes[target])
        print(f"{target=} {pages=}", flush=True)
        if pages < 3000:
            raise ValueError("expected at least 3000 pages")
        verify(folder, run, reader, target, pages, 3 if font else 2)
    if dual and indexes[targets[0]] == indexes[targets[1]]:
        raise ValueError("expected different pagination across targets")


def verify(folder, run, reader, target, pages, expected_chunks):
    def export(name, *extra):
        return run(reader, "export", "book.typs", name, "--target", target, "--format", "pdf", *extra)

    def probe(number):
        start = time.perf_counter()
        res = export("single.pdf", "--page", str(number))
        ms = (time.perf_counter() - start) * 1000
        match = re.search(r"chunks=(\d+) bytes_read=(\d+) bytes_expanded=(\d+)", res.stderr)
        if not match or int(match[1]) != expected_chunks:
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
    parser.add_argument("--dual", action="store_true", help="Check two indexes in one book")
    parser.add_argument("--font", type=Path, help="Embed a font and check the additional bundle read")
    parser.add_argument("--navigation", type=Path, help="Path to typiset_navigation")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        benchmark(Path(tmp), args.compiler.resolve(), args.reader.resolve(), args.blocks,
                  args.dual, args.font.resolve() if args.font else None,
                  args.navigation.resolve() if args.navigation else None)
