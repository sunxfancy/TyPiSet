"""Create and smoke-test a relocatable TyPiSet archive from a Release build."""
import argparse
import hashlib
from pathlib import Path
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
FONT_SHA256 = "050080d9255a86808f2945bffac582b31ef32bc36411ce29563b4961670c66f9"


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def smoke_test(folder, work):
    cli = folder / ("typiset.exe" if os.name == "nt" else "typiset")
    if sys.platform in ("linux", "darwin"):
        command = ["otool", "-L"] if sys.platform == "darwin" else ["ldd"]
        libraries = subprocess.check_output([*command, cli], text=True)
        if "libicu" in libraries or "not found" in libraries or "/opt/homebrew/" in libraries:
            raise RuntimeError(f"Unexpected runtime dependency\n{libraries}")

    env = os.environ.copy()
    env.pop("TYPISET_FONT", None)
    for test in ("paper_init.py", "live_preview.py"):
        subprocess.run([sys.executable, ROOT / "tests" / test, cli],
                       cwd=work, env=env, check=True, timeout=120)

    # Exercise executable-relative font discovery outside the checkout.
    (work / "sample.md").write_text("# 中文排版\n\n从解压目录运行。\n", encoding="utf8")
    subprocess.run([cli, "build", "sample.md", "book.typs"], cwd=work, env=env, check=True)
    subprocess.run([cli, "export", "book.typs", "book.pdf", "--target", "595x842",
                    "--format", "pdf"], cwd=work, env=env, check=True)
    if not (work / "book.pdf").read_bytes().startswith(b"%PDF-"):
        raise RuntimeError("Chinese PDF export failed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", type=Path, default=ROOT / "build")
    parser.add_argument("--output", type=Path, default=ROOT / "build" / "packages")
    parser.add_argument("--icu-license", type=Path, required=os.name != "nt")
    parser.add_argument("--tag", help="Require vMAJOR.MINOR.PATCH matching the build")
    args = parser.parse_args()
    version = (args.build / "VERSION").read_text().strip()
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version):
        parser.error("invalid build version")
    if args.tag is not None and args.tag != "v" + version:
        parser.error(f"expected tag v{version}")
    commit = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    repo = os.environ.get("GITHUB_REPOSITORY", "sunxfancy/TyPiSet")
    system = {"darwin": "macos", "linux": "linux", "win32": "windows"}[sys.platform]
    arch = platform.machine().lower().replace("amd64", "x86_64").replace("aarch64", "arm64")
    label = version if args.tag else f"{version}-dev.{commit[:10]}"
    name = f"TyPiSet-{label}-{system}-{arch}"
    font = ROOT / "test-fonts" / "NotoSerifSC.ttf"
    if digest(font) != FONT_SHA256:
        parser.error("unexpected Noto Serif SC font, run cmake -P tests/fonts.cmake")
    args.output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        stage = Path(tmp) / "stage"
        folder = stage / name
        subprocess.run(["cmake", "--install", args.build, "--config", "Release",
                        "--component", "runtime", "--prefix", folder], check=True)
        (folder / "fonts").mkdir()
        shutil.copyfile(font, folder / "fonts" / font.name)
        shutil.copyfile(ROOT / "third_party/notoserifsc/OFL.txt", folder / "fonts/OFL.txt")
        if args.icu_license:
            shutil.copyfile(args.icu_license, folder / "licenses/ICU.txt")
        (folder / "SOURCE.txt").write_text(
            f"TyPiSet {label}\nhttps://github.com/{repo}/tree/{commit}\n", encoding="utf8")
        fmt = "zip" if os.name == "nt" else "gztar"
        archive = Path(shutil.make_archive(str(args.output.resolve() / name), fmt, stage, name))
        extracted = Path(tmp) / "unpacked project"
        shutil.unpack_archive(archive, extracted)
        smoke_test(extracted / name, extracted)
        archive.with_name(archive.name + ".sha256").write_bytes(
            f"{digest(archive)}  {archive.name}\n".encode("ascii"))
        print(archive)


if __name__ == "__main__":
    main()
