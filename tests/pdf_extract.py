"""Check logical extraction of the complete examples/scripts.md sample."""

import argparse
import difflib
import sys

import pymupdf


# Keep the decomposed accent and every space, including the heading gaps.
PAPER = """多种文字，同一页
TyPiSet   /   06
1   从字符到字形
同一串字符，在不同的字体与语境中，可以有不同的写法。观察下面的连字、
重音和元音符号。
office   affinity   efficient   cafe\u0301
Typography and the art of reading
नमस्ते दुनिया। हिन्दी में आपका स्वागत है।
2   从右向左阅读
العَرَبِيَّةُ لغة جميلة. مرحبًا بالعالم!
שלום עולם! הספר יצא בשנת 2026.
3   同一行里的两个方向
TyPiSet 2026 — مرحبًا بالعالم — שלום עולם
الصفحة (12) من كتاب TyPiSet 2026 باللغة العربية.
中文与 English 混排，数字 12345 保持原有次序。
1
"""

PHONE = (
    PAPER.replace("连字、\n重音", "连字、重音")
    .replace("有不同", "有不\n同")
    .replace("原有次序", "原有\n次序")
)


def check(path):
    with pymupdf.open(path) as document:
        if len(document) != 1:
            raise ValueError(f"{path}: expected one page, got {len(document)}")
        page = document[0]
        size = (page.rect.width, page.rect.height)
        expected = {(595, 842): PAPER, (300, 640): PHONE}[size]
        actual = page.get_text()
    if actual != expected:
        diff = difflib.unified_diff(
            expected.splitlines(True), actual.splitlines(True), "expected", path
        )
        sys.stderr.writelines(diff)
        raise SystemExit(1)
    print(f"{path}: matched all {len(expected)} characters")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("pdf", nargs="+")
    for pdf in parser.parse_args().pdf:
        check(pdf)
