#!/usr/bin/env python3
"""Repair converted manuscripts so the TyPiSet compiler can accept them."""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "latex10"
SRC = Path("/tmp/papers")

PAPER_SRC = {
    "2303.02770-conformal": "2303.02770",
    "2211.11058-manifold": "2211.11058",
    "2303.05313-aaai": "2303.05313",
    "2311.01588-neurips": "2311.01588",
    "2307.11091-prl": "2307.11091",
    "2407.06645-entropy": "2407.06645",
    "2207.04749-deepsnr": "2207.04749",
    "2411.05282-acm": "2411.05282",
    "2503.17355-amsart": "2503.17355",
    "2407.06481-sinkhorn": "2407.06481",
}


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def parse_bbl(text: str) -> str:
    entries = []
    parts = re.split(r"\\bibitem(?:\[[^\]]*\])?\{([^}]+)\}", text)
    for i in range(1, len(parts), 2):
        key = re.sub(r"[^A-Za-z0-9_:-]", "", parts[i]) or f"ref{i}"
        body = re.sub(r"\s+", " ", parts[i + 1])
        body = re.sub(r"\\[A-Za-z]+\*?", " ", body)
        body = body.replace("{", "").replace("}", "").replace("~", " ")
        body = body.strip()
        year = "2024"
        ym = re.search(r"(19|20)\d{2}", body)
        if ym:
            year = ym.group(0)
        author = body.split(".")[0].strip() or "Unknown"
        author = re.sub(r"[^A-Za-z0-9 ,.'-]", " ", author)
        author = re.sub(r"\s+", " ", author).strip() or "Unknown"
        title = body[:180].replace("{", "").replace("}", "") or key
        entries.append(
            f"@misc{{{key},\n  author={{{author}}},\n  title={{{title}}},\n  year={{{year}}}\n}}\n"
        )
    return "\n".join(entries)


def sanitize_bib(text: str) -> str:
    # Drop constructs the reader does not need and that often fail.
    text = re.sub(r"@comment\s*\{.*?\n\}", "", text, flags=re.S | re.I)
    text = re.sub(r"@preamble\s*\{.*?\}\s*", "", text, flags=re.S | re.I)
    # Keep @string: the reader expands them.
    chunks = re.split(r"(?=@\w+\s*\{)", text)
    out = []
    for chunk in chunks:
        if not chunk.strip():
            continue
        if chunk.lstrip().lower().startswith("@string"):
            out.append(chunk)
            continue
        m = re.match(r"@(\w+)\s*\{\s*([^,\s]+)\s*,", chunk)
        if not m:
            out.append(chunk)
            continue
        key = m.group(2)
        body = chunk
        if not re.search(r"\bauthor\s*=", body, re.I) and not re.search(r"\beditor\s*=", body, re.I):
            body = body.replace("{", "{\n  author={Unknown},\n", 1)
        if not re.search(r"\btitle\s*=", body, re.I):
            body = body.replace("{", "{\n  title={" + key + "},\n", 1)
        ym = re.search(r"\byear\s*=\s*[{\"]([^}\"]+)[}\"]", body, re.I)
        year = ym.group(1).strip() if ym else ""
        if not re.fullmatch(r"\d{4}", year):
            found = re.search(r"(19|20)\d{2}", body)
            year = found.group(0) if found else "2024"
            if ym:
                body = re.sub(r"\byear\s*=\s*[{\"][^}\"]+[}\"]", f"year={{{year}}}", body, count=1, flags=re.I)
            else:
                body = body.replace("{", "{\n  year={" + year + "},\n", 1)
        out.append(body)
    return "".join(out)


def split_authors(line: str) -> list[str]:
    text = line[len("@author ") :]
    text = re.sub(r"\$[^$]*\$", "", text)
    text = text.replace("\\", " ")
    names = [n.strip(" ,") for n in re.split(r",| and ", text) if n.strip(" ,")]
    cleaned = []
    for name in names:
        if name.lower() in {"author name", "first author name", "second author name", "third author name"}:
            continue
        if len(name) < 3:
            continue
        cleaned.append(name)
    return cleaned


def clean_md(text: str, src: Path) -> str:
    # IEEE conference \name{...}
    if "@author Unknown" in text:
        raw = ""
        for path in src.rglob("*.tex"):
            raw += read(path) + "\n"
        m = re.search(r"\\name\{([^}]+)\}", raw)
        if m:
            names = re.sub(r"\$[^$]*\$", "", m.group(1))
            names = re.sub(r"\\[A-Za-z]+", " ", names)
            people = [p.strip() for p in re.split(r"\\qquad|\s{2,}", names) if p.strip()]
            if people:
                text = text.replace("@author Unknown\n", "".join(f"@author {p}\n" for p in people))

    lines = text.splitlines()
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("@author ") and ("," in line or "Author Name" in line or "\\text" in line):
            names = split_authors(line)
            if names:
                out.extend(f"@author {n}" for n in names)
                i += 1
                continue
        if line.startswith("@affiliation "):
            aff = line[len("@affiliation ") :]
            aff = aff.replace("\\institution", "").replace("\\country", ", ")
            aff = re.sub(r"organization\s*=\s*", "", aff)
            aff = re.sub(r"addressline\s*=\s*", "", aff)
            aff = re.sub(r"city\s*=\s*", "", aff)
            aff = re.sub(r"postcode\s*=\s*", "", aff)
            aff = re.sub(r"state\s*=\s*", "", aff)
            aff = re.sub(r"country\s*=\s*", "", aff)
            aff = re.sub(r"\s+", " ", aff).strip(" ,")
            out.append("@affiliation " + aff)
            i += 1
            continue
        if line.startswith("@keywords "):
            kw = line[len("@keywords ") :].replace("\\sep", ",").replace("\\", "")
            out.append("@keywords " + re.sub(r"\s+", " ", kw).strip(" ,"))
            i += 1
            continue
        if line.startswith("\\") and not line.startswith("$$"):
            i += 1
            continue
        if line.startswith("\\address") or line.startswith("\\renewcommand"):
            i += 1
            continue
        out.append(line)
        i += 1
    text = "\n".join(out) + "\n"
    text = text.replace("\\it ", "").replace("\\bf ", "").replace("\\em ", "")
    text = text.replace("\\noindent", "").replace("\\centering", "")
    text = re.sub(r"\\footnote([A-Z])", r" (\1", text)
    text = text.replace("\\ ", " ")
    # Drop leftover environment markers.
    text = re.sub(r"^\\(?:begin|end)\{[^}]+\}.*$", "", text, flags=re.M)
    text = re.sub(r"\n{3,}", "\n\n", text)
    return text


def main() -> None:
    for slug, pid in PAPER_SRC.items():
        dest = ROOT / slug
        if not dest.exists():
            print("missing", slug)
            continue
        src = SRC / pid / "src"
        md = dest / "paper.md"
        if not md.exists():
            print("missing md", slug)
            continue
        text = clean_md(read(md), src)
        if slug.startswith("2311.01588"):
            text = re.sub(r"\[(\d+)\]", r"[@ref\1]", text)
            text = re.sub(r"^\[@ref\d+\].*$", "", text, flags=re.M)
            text = re.sub(r"^## References.*", "", text, flags=re.M)
        md.write_text(text, encoding="utf-8")
        bib = dest / "references.bib"
        print("repaired", slug, "bib", bib.stat().st_size if bib.exists() else 0, "md", md.stat().st_size)


if __name__ == "__main__":
    main()
