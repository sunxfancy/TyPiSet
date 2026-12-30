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
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        # 4096 GB2312 ideographs in Unicode order.
        chars = "".join(chr(cp) for cp in range(0x4e00, 0xa000)
                        if chr(cp).encode("gb2312", errors="ignore"))[:4096]
        paragraphs = [chars[i:i + 128] for i in range(0, len(chars), 128)]
        source = "@page 240 360 20 1 12\n\n" + "\n\n".join(paragraphs * 4)
        (root / "book.md").write_text(source, encoding="utf8")
        subprocess.run([args.compiler.resolve(), "build", "book.md", "book.typs",
                        "--font", args.font.resolve()], cwd=root, check=True)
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
                if expected.setdefault(i, data) != data:
                    raise ValueError(f"Different PDFs on page {i+1}")


if __name__ == "__main__":
    main()
