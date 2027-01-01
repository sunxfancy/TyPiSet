"""Exercise a live incremental build and compare it with a clean build."""
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def wait_for(log, marker, process):
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        if marker in log.read_bytes():
            return
        if process.poll() is not None:
            break
        time.sleep(0.05)
    raise AssertionError(log.read_bytes())


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    source = root / "paper.md"
    output = root / "paper.typs"
    fresh = root / "fresh.typs"
    log = root / "watch.log"
    style = root / "paper.scss"
    style.write_bytes(b"p { color: #123456; }")
    source.write_bytes(b"@article\n# Test\n## Intro\nAlpha $x+1$\n\nBeta")
    command = [sys.argv[1], "build", source, output, "--style", style]
    with log.open("wb") as stream:
        process = subprocess.Popen(command + ["--watch"], stderr=stream)
        try:
            wait_for(log, b"reused_formulas=0", process)
            original = output.read_bytes()
            source.write_bytes(b"invalid\x01")
            wait_for(log, b"reserved input character", process)
            assert output.read_bytes() == original
            source.write_bytes(b"@article\n# Test\n## Intro\nAdded\n\nAlpha $x+1$\n\nBeta")
            wait_for(log, b"reused_formulas=1", process)
            assert output.read_bytes() != original
            style.write_bytes(b"p { color: #654321; font-size: 14pt; }")
            command[3] = fresh
            subprocess.run(command, check=True)
            expected = fresh.read_bytes()
            deadline = time.monotonic() + 10
            while True:
                try:
                    if output.read_bytes() == expected:
                        break
                except PermissionError:
                    # Windows can deny reads while the watcher replaces the file.
                    if time.monotonic() >= deadline:
                        raise
                if time.monotonic() >= deadline:
                    raise AssertionError(log.read_bytes())
                time.sleep(0.05)
        finally:
            process.terminate()
            process.wait(timeout=5)
