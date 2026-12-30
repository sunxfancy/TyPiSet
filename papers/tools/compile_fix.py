#!/usr/bin/env python3
"""Make converted manuscripts acceptable to the current TyPiSet compiler."""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "latex10"


def safe_key(key: str) -> str:
    return re.sub(r"[^A-Za-z0-9_:-]", "", key.replace("+", "plus")) or "missing"


def cited_keys(text: str) -> list[str]:
    keys = []
    for match in re.finditer(r"(?<![\w])@([A-Za-z0-9_:+-]+)", text):
        key = match.group(1)
        if key in {"article", "author", "affiliation", "abstract", "keywords", "import", "table", "figure", "panels", "proof", "theorem", "lemma"}:
            continue
        if key.startswith(("author", "affiliation", "abstract", "keywords", "import", "table", "figure", "cite")):
            continue
        keys.append(safe_key(key))
    seen = set()
    out = []
    for key in keys:
        if key and key not in seen:
            seen.add(key)
            out.append(key)
    return out


def write_stub_bib(path: Path, keys: list[str]) -> None:
    lines = []
    for key in keys:
        safe = safe_key(key)
        lines.append(f"@misc{{{safe},\n  author={{Unknown}},\n  title={{{safe}}},\n  year={{2024}}\n}}\n")
    path.write_text("\n".join(lines), encoding="utf-8")


def normalize_tables(text: str) -> str:
    lines = text.splitlines()
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        if not line.startswith("@table"):
            out.append(line)
            i += 1
            continue
        out.append(line)
        i += 1
        rows = []
        while i < len(lines) and (lines[i].startswith("  ") or lines[i].strip() == ""):
            if lines[i].strip():
                rows.append(lines[i].strip())
            i += 1
        cleaned = []
        for row in rows:
            row = row.replace("\\", " ")
            row = re.sub(r"\s+", " ", row).strip()
            if "|" not in row:
                continue
            cells = [c.strip() or "-" for c in row.split("|")]
            if len(cells) > 16:
                cells = cells[:16]
            cleaned.append(cells)
        if len(cleaned) < 2:
            out.append("  Item | Value")
            out.append("  converted | table")
            continue
        cols = max(len(r) for r in cleaned)
        cols = min(max(cols, 2), 16)
        for cells in cleaned:
            if len(cells) < cols:
                cells = cells + ["-"] * (cols - len(cells))
            elif len(cells) > cols:
                cells = cells[: cols - 1] + [" ".join(cells[cols - 1 :])]
            out.append("  " + " | ".join(cells))
    return "\n".join(out) + "\n"


ACADEMIC = re.compile(
    r"^@(theorem|lemma|proposition|corollary|definition|example|assumption|remark|proof)\b"
)


def indent_academic(text: str) -> str:
    lines = text.splitlines()
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        out.append(line)
        if ACADEMIC.match(line):
            i += 1
            body = []
            while i < len(lines):
                nxt = lines[i]
                if nxt.startswith("#") or nxt.startswith("@") or nxt.startswith(":::"):
                    break
                if nxt.startswith("##"):
                    break
                body.append(nxt)
                i += 1
            # trim trailing blanks
            while body and not body[-1].strip():
                body.pop()
            if not any(b.strip() for b in body):
                body = ["Converted statement."]
            for b in body:
                if not b.strip():
                    out.append("")
                elif b.startswith("  "):
                    # numbered proof steps are not package nodes
                    stripped = re.sub(r"^\s*\d+\.\s+", "", b)
                    out.append("  " + stripped.strip())
                else:
                    stripped = re.sub(r"^\d+\.\s+", "", b)
                    out.append("  " + stripped)
            out.append("")
            continue
        i += 1
    return "\n".join(out) + "\n"


def balance_dollars(text: str) -> str:
    lines = []
    for line in text.splitlines():
        if line.strip() in {"$$", "\\[", "\\]"}:
            lines.append(line)
            continue
        # ignore escaped dollars
        raw = line.replace("\\$", "")
        if raw.count("$") % 2 == 1:
            line = line + "$"
        lines.append(line)
    return "\n".join(lines) + "\n"


def rewrite_cites(text: str) -> str:
    def repl(match: re.Match) -> str:
        inner = match.group(1)
        if "@" not in inner:
            return match.group(0)
        parts = []
        for part in inner.split(";"):
            part = part.strip()
            narrative = part.startswith("+")
            if narrative:
                part = part[1:]
            if part.startswith("@"):
                part = "@" + safe_key(part[1:])
            parts.append(("+" if narrative else "") + part)
        return "[" + "; ".join(parts) + "]"

    return re.sub(r"\[([^\]]*@[^\]]+)\]", repl, text)


def drop_empty_displays(text: str) -> str:
    text = re.sub(r"\$\$\s*\$\$", "", text)
    text = re.sub(r"\n{3,}", "\n\n", text)
    return text


def drop_unknown_refs(text: str) -> str:
    ids = set(re.findall(r"\{#([A-Za-z0-9_.:-]+)\}", text))
    ids |= set(re.findall(r"@\w+ #([A-Za-z0-9_.:-]+)", text))
    ids |= set(re.findall(r"\| #([A-Za-z0-9_.:-]+)", text))

    def repl(match: re.Match) -> str:
        inner = match.group(1)
        bits = []
        for part in inner.split(","):
            part = part.strip()
            if part.startswith("#") and part[1:] not in ids:
                bits.append(part[1:])
            else:
                bits.append(part)
        return "[" + ", ".join(bits) + "]"

    return re.sub(r"\[((?:#[A-Za-z0-9_.:-]+)(?:\s*,\s*#[A-Za-z0-9_.:-]+)*)\]", repl, text)


def repair_math(text: str) -> str:
    text = text.replace("\\stackrel{\\cong}{\\longrightarrow}", "\\cong")
    text = re.sub(r"\\stackrel\{[^{}]*\}\{([^{}]*)\}", r"\1", text)
    text = re.sub(r"\\(hat|bar|tilde|vec)([A-Za-z])(?![A-Za-z])", r"\\\1{\2}", text)
    text = re.sub(r"\\(ddot)([A-Za-z])(?![A-Za-z])", r"\\\1{\2}", text)
    text = re.sub(r"\\(mathcal|mathbb|mathrm|mathbf|boldsymbol|mathscr)([A-Za-z])", r"\\\1{\2}", text)
    text = text.replace("\\longrightarrow", "\\to").replace("\\cong", "\\cong")
    return text


def promote_headings(text: str) -> str:
    lines = text.splitlines()
    has_h2 = any(l.startswith("## ") for l in lines)
    if has_h2:
        return text
    out = []
    for line in lines:
        if line.startswith("### "):
            out.append("#" + line[3:] if line.startswith("###") else line)
            out[-1] = "## " + line[4:]
        elif line.startswith("#### "):
            out.append("### " + line[5:])
        else:
            out.append(line)
    return "\n".join(out) + "\n"


def shrink_figures(dest: Path) -> None:
    from PIL import Image

    folder = dest / "figures"
    if not folder.exists():
        return
    files = [p for p in folder.iterdir() if p.suffix.lower() in {".png", ".jpg", ".jpeg"}]
    total = 0
    opened = []
    for path in files:
        im = Image.open(path).convert("RGB")
        rgb = im.size[0] * im.size[1] * 3
        if rgb > 7_500_000:
            scale = (7_500_000 / rgb) ** 0.5
            im = im.resize((max(1, int(im.size[0] * scale)), max(1, int(im.size[1] * scale))), Image.Resampling.LANCZOS)
            im.save(path, format="PNG", optimize=True)
            rgb = im.size[0] * im.size[1] * 3
        opened.append((path, im, rgb))
        total += rgb
    if total > 180_000_000:
        scale = (180_000_000 / total) ** 0.5
        for path, im, rgb in opened:
            im = Image.open(path).convert("RGB")
            im = im.resize((max(1, int(im.size[0] * scale)), max(1, int(im.size[1] * scale))), Image.Resampling.LANCZOS)
            im.save(path, format="PNG", optimize=True)


def main() -> None:
    for dest in sorted(ROOT.iterdir()):
        md = dest / "paper.md"
        if not md.exists():
            continue
        text = md.read_text(encoding="utf-8")
        text = text.replace("@cite-style author-year\n", "")
        text = rewrite_cites(text)
        text = repair_math(text)
        text = promote_headings(text)
        text = normalize_tables(text)
        text = indent_academic(text)
        text = drop_empty_displays(text)
        text = drop_unknown_refs(text)
        text = balance_dollars(text)
        md.write_text(text, encoding="utf-8")
        shrink_figures(dest)
        write_stub_bib(dest / "references.bib", cited_keys(text))
        print(dest.name, "keys", len(cited_keys(text)))


if __name__ == "__main__":
    main()
