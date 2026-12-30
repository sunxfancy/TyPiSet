"""Compare two independent processes retaining 32 Chinese pages each."""
import argparse
from pathlib import Path
import subprocess
import tempfile

import fitz


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("compiler", "navigation", "font"):
        parser.add_argument(arg, type=Path)
    parser.add_argument("--math", action="store_true", help="Exercise nominal and shaped glyphs together")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        # 4096 GB2312 ideographs in Unicode order.
        chars = "".join(chr(cp) for cp in range(0x4e00, 0xa000)
                        if chr(cp).encode("gb2312", errors="ignore"))[:4096]
        paragraphs = [chars[i:i + 128] for i in range(0, len(chars), 128)]
        source = "@page 240 360 20 1 12\n\n" + "\n\n".join(paragraphs * 4)
        if args.math:
            source = source.replace("\n\n", "\n\nTest? $x^2+1$\n\n", 1)
        (root / "book.md").write_text(source, encoding="utf8")
        subprocess.run([args.compiler.resolve(), "build", "book.md", "book.typs",
                        "--font", args.font.resolve()], cwd=root, check=True)
        subprocess.run([args.compiler.resolve(), "export", "book.typs", "full.pdf",
                        "--target", "240x360", "--format", "pdf"], cwd=root, check=True)
        with fitz.open(root / "full.pdf") as full:
            reference = [(full[i].get_text(), full[i].get_pixmap().digest) for i in range(32)]
            font_size = sum(len(full.extract_font(f[0])[3]) for f in full[0].get_fonts())
        if args.math and "x^2+1" not in reference[0][0]:
            raise ValueError("Missing selectable formula")
        expected = {}
        for mode in ("editable", "shared"):
            subprocess.run([args.navigation.resolve(), "book.typs", "0", mode],
                           cwd=root, check=True)
            for i in range(32):
                path = root / f"{mode}-pages" / f"{i}.pdf"
                data = path.read_bytes()
                path.unlink()
                with fitz.open(stream=data, filetype="pdf") as doc:
                    if len(doc) != 1 or not any(c in chars for c in doc[0].get_text()):
                        raise ValueError(f"Missing Chinese text on page {i+1}")
                    if (doc[0].get_text(), doc[0].get_pixmap().digest) != reference[i]:
                        raise ValueError(f"Full and indexed layout differ on page {i+1}")
                    embedded = sum(len(doc.extract_font(f[0])[3]) for f in doc[0].get_fonts())
                    if not embedded or (font_size >= 256 * 1024 and embedded >= font_size):
                        raise ValueError(f"Unexpected page font size on page {i+1}")
                if expected.setdefault(i, data) != data:
                    raise ValueError(f"Different PDFs on page {i+1}")
        sizes = [len(data) for data in expected.values()]
        print(f"{font_size=} first_pdf={sizes[0]} largest_pdf={max(sizes)}")


if __name__ == "__main__":
    main()
