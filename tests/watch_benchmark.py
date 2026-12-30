"""Measure dual-size watch builds and verify both revisions against clean builds."""
import argparse
from pathlib import Path
from queue import Queue
from statistics import median
import subprocess
import tempfile
from threading import Thread
import time


def benchmark(compiler, folder, formulas, rounds):
    header = "@article\n@page 595 842 52 1 12\n@page 320 600 22 1 12\n# Test\n## Intro\n"
    blocks = [
        f"Observation {i} reports the estimated value from the previous experiment."
        + (rf" $x_{{{i}}}=\frac{{a+b}}{{{i+1}}}$" if i < formulas else "")
        for i in range(500)
    ]
    source = folder / "paper.md"
    output = folder / "paper.typs"
    command = [compiler, "build", source, output]
    variants = []
    expected = []
    for edit in ("Edit A", "Edit B"):
        data = header + "\n\n".join(blocks[:250] + [edit] + blocks[250:])
        variants.append(data.encode())
        source.write_bytes(variants[-1])
        subprocess.run(command, check=True)
        expected.append(output.read_bytes())
    if expected[0] == expected[1]:
        raise RuntimeError("fixture edits produced identical outputs")

    messages = Queue()
    watcher = subprocess.Popen(command + ["--watch"], stderr=subprocess.PIPE, text=True)

    def read_log():
        for line in watcher.stderr:
            messages.put(line)

    def result():
        line = messages.get(timeout=60)
        if not line.startswith("watch: built "):
            raise RuntimeError(line)
        return dict(item.split("=", 1) for item in line.split() if "=" in item)

    Thread(target=read_log, daemon=True).start()
    compile_times = []
    latencies = []
    try:
        result()
        for i in range(rounds + 2):
            revision = i % 2
            start = time.perf_counter()
            source.write_bytes(variants[revision])
            stats = result()
            elapsed = 1000 * (time.perf_counter() - start)
            if output.read_bytes() != expected[revision]:
                raise RuntimeError(f"watch output differs at edit {i}")
            if i >= 2:
                compile_times.append(float(stats["compile_ms"]))
                latencies.append(elapsed)
        print(f"{formulas:3} formulas  compile {median(compile_times):6.2f} ms  "
              f"save to output {median(latencies):6.2f} ms  "
              f"measurements {stats['reused_measurements']}  plans {stats['reused_plans']}")
    finally:
        watcher.terminate()
        watcher.wait(timeout=5)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("compiler", type=Path)
    parser.add_argument("--rounds", type=int, default=20)
    args = parser.parse_args()
    if args.rounds < 1:
        parser.error("--rounds must be positive")
    with tempfile.TemporaryDirectory() as directory:
        for count in (0, 50, 500):
            benchmark(args.compiler.resolve(), Path(directory), count, args.rounds)
