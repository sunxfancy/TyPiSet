"""Extract PDF text with PyMuPDF and compare it with golden files."""

import argparse
import difflib
import re
import sys
from pathlib import Path

try:
    import pymupdf
except ImportError:
    pymupdf = None

ROOT = Path(__file__).resolve().parent
DEFAULT_GOLDEN = ROOT / "golden"
SIZE_STEM = re.compile(r"(?:^|-)(\d+)x(\d+)$")
MISSING_PYMUPDF = 77


def configure_stdio():
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8")


def require_pymupdf():
    if pymupdf is None:
        print("PyMuPDF is required: python -m pip install pymupdf==1.26.7", file=sys.stderr)
        raise SystemExit(MISSING_PYMUPDF)


def extract(path):
    require_pymupdf()
    path = Path(path)
    with pymupdf.open(path) as document:
        if document.page_count == 0:
            raise ValueError(f"{path}: empty PDF")
        match = SIZE_STEM.search(path.stem)
        expected_size = (int(match.group(1)), int(match.group(2))) if match else None
        pages = []
        for index, page in enumerate(document, start=1):
            size = (page.rect.width, page.rect.height)
            if expected_size and size != expected_size:
                raise ValueError(
                    f"{path}: page {index} is {size[0]:g}x{size[1]:g}, "
                    f"expected {expected_size[0]}x{expected_size[1]}"
                )
            pages.append(page.get_text())
        return "\f".join(pages)


def golden_file(pdf, golden_dir):
    return Path(golden_dir) / f"{Path(pdf).stem}.txt"


def read_golden(path):
    return path.read_text(encoding="utf-8").replace("\r\n", "\n")


def write_golden(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8", newline="\n")


def compare(pdf, golden_dir, update):
    pdf = Path(pdf)
    if not pdf.is_file():
        raise FileNotFoundError(f"{pdf}: PDF not found")
    actual = extract(pdf)
    target = golden_file(pdf, golden_dir)
    if update:
        write_golden(target, actual)
        print(f"{pdf}: wrote {target} ({len(actual)} characters)")
        return
    if not target.is_file():
        raise FileNotFoundError(f"{pdf}: missing golden {target}")
    expected = read_golden(target)
    if actual != expected:
        sys.stderr.writelines(
            difflib.unified_diff(
                expected.splitlines(True),
                actual.splitlines(True),
                str(target),
                str(pdf),
            )
        )
        raise SystemExit(f"{pdf}: extracted text does not match {target}")
    print(f"{pdf}: matched all {len(expected)} characters")


def collect_from_dir(directory, golden_dir):
    directory = Path(directory)
    if not directory.is_dir():
        raise FileNotFoundError(f"{directory}: directory not found")
    pdfs = []
    for golden in sorted(Path(golden_dir).glob("*.txt")):
        pdf = directory / f"{golden.stem}.pdf"
        if pdf.is_file():
            pdfs.append(pdf)
    if not pdfs:
        raise FileNotFoundError(
            f"{directory}: no PDFs matching goldens in {golden_dir}"
        )
    return pdfs


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pdf", nargs="*", type=Path, help="PDF files to check")
    parser.add_argument(
        "--golden",
        type=Path,
        default=DEFAULT_GOLDEN,
        help="directory of UTF-8 golden text files named after each PDF stem",
    )
    parser.add_argument(
        "--from-dir",
        type=Path,
        action="append",
        default=[],
        help="check every PDF in this directory that has a matching golden",
    )
    parser.add_argument(
        "--update",
        action="store_true",
        help="write extracted text to the golden files",
    )
    parser.add_argument(
        "--dump",
        action="store_true",
        help="print extracted text without comparing goldens",
    )
    args = parser.parse_args(argv)
    if args.dump and args.update:
        parser.error("use either --dump or --update")
    if not args.pdf and not args.from_dir:
        parser.error("pass PDF files or --from-dir")
    return args


def main(argv=None):
    configure_stdio()
    args = parse_args(argv)
    try:
        pdfs = list(args.pdf)
        for directory in args.from_dir:
            if args.update or args.dump:
                found = sorted(Path(directory).glob("*.pdf"))
                if not found:
                    raise FileNotFoundError(f"{directory}: no PDF files")
                pdfs.extend(found)
            else:
                pdfs.extend(collect_from_dir(directory, args.golden))
        if not pdfs:
            raise FileNotFoundError("no PDF files to check")
        for pdf in pdfs:
            if args.dump:
                sys.stdout.write(extract(pdf))
            else:
                compare(pdf, args.golden, args.update)
    except (FileNotFoundError, ValueError) as error:
        raise SystemExit(error) from error


if __name__ == "__main__":
    main()
