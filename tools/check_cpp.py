"""Check every tracked project C++ source against the active CMake build."""

import argparse
import concurrent.futures
import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCES = {".cpp", ".cc", ".cxx"}
HEADERS = {".hpp", ".hh", ".h", ".hxx"}


def tracked_files():
    output = subprocess.check_output(
        ["git", "ls-files", "-z", "--", ".", ":!third_party", ":!tests/golden"], cwd=ROOT
    )
    return [
        Path(name)
        for name in output.decode().split("\0")
        if Path(name).suffix in SOURCES | HEADERS
    ]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=Path("build"))
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--format-only", action="store_true")
    args = parser.parse_args()
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    files = tracked_files()
    if not files:
        parser.error("No tracked C++ files found")
    if args.format_only:
        return subprocess.call(["clang-format", "--dry-run", "--Werror", *files], cwd=ROOT)

    build = args.build.resolve()
    database = json.loads((build / "compile_commands.json").read_text(encoding="utf-8"))
    compiled = {(Path(row["directory"]) / row["file"]).resolve() for row in database}
    sources = [p for p in files if p.suffix in SOURCES]
    missing = [str(p) for p in sources if (ROOT / p).resolve() not in compiled]
    if missing:
        parser.error("Missing from compilation database: " + ", ".join(missing))

    # Start large test suites early so their analysis overlaps smaller files.
    sources.sort(key=lambda path: (ROOT / path).stat().st_size, reverse=True)

    def analyze(path):
        print(f"Checking {path}", flush=True)
        return subprocess.call(
            ["clang-tidy", "-p", build, "--warnings-as-errors=*", path], cwd=ROOT
        )

    print(f"Checking {len(sources)} translation units", flush=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        results = list(pool.map(analyze, sources))
    return int(any(results))


if __name__ == "__main__":
    raise SystemExit(main())
