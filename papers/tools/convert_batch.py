#!/usr/bin/env python3
"""Convert a folder of arXiv LaTeX sources into TyPiSet manuscripts."""

from __future__ import annotations

import json
import re
import shutil
import subprocess
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
import convert_latex as cl

Image.MAX_IMAGE_PIXELS = None

ROOT = Path("/tmp/papers")
OUT = Path(__file__).resolve().parents[1] / "latex10"
STYLES = OUT / "styles"

PAPERS = [
    {
        "id": "2303.02770",
        "slug": "2303.02770-conformal",
        "main": "coverage.tex",
        "style": "single",
        "venue": "Statistics & Probability Letters / elsarticle",
        "license": "CC BY 4.0",
    },
    {
        "id": "2211.11058",
        "slug": "2211.11058-manifold",
        "main": "conference-convergence.tex",
        "style": "ieee",
        "venue": "IEEE conference / spconf",
        "license": "CC0 1.0",
    },
    {
        "id": "2303.05313",
        "slug": "2303.05313-aaai",
        "main": "main.tex",
        "style": "twocol",
        "venue": "AAAI 2023",
        "license": "CC BY 4.0",
    },
    {
        "id": "2311.01588",
        "slug": "2311.01588-neurips",
        "main": "neurips_2023_arXiv.tex",
        "style": "single",
        "venue": "NeurIPS 2023",
        "license": "CC BY 4.0",
    },
    {
        "id": "2307.11091",
        "slug": "2307.11091-prl",
        "main": "main.tex",
        "style": "twocol",
        "venue": "Physical Review Letters / revtex4-2",
        "license": "CC BY 4.0",
    },
    {
        "id": "2407.06645",
        "slug": "2407.06645-entropy",
        "main": "neurips_2024.tex",
        "style": "single",
        "venue": "NeurIPS 2024",
        "license": "CC BY 4.0",
    },
    {
        "id": "2207.04749",
        "slug": "2207.04749-deepsnr",
        "main": "main.tex",
        "style": "twocol",
        "venue": "Physical Review D / revtex4-2",
        "license": "CC BY 4.0",
    },
    {
        "id": "2411.05282",
        "slug": "2411.05282-acm",
        "main": "main.tex",
        "style": "acm",
        "venue": "ISCA 2025 / acmart sigconf",
        "license": "CC BY 4.0",
    },
    {
        "id": "2503.17355",
        "slug": "2503.17355-amsart",
        "main": "arXiv.tex",
        "style": "single",
        "venue": "amsart",
        "license": "CC BY 4.0",
    },
    {
        "id": "2407.06481",
        "slug": "2407.06481-sinkhorn",
        "main": "main.tex",
        "style": "single",
        "venue": "article",
        "license": "CC BY 4.0",
    },
]


def find_main(src: Path, preferred: str) -> Path:
    cand = src / preferred
    if cand.exists():
        return cand
    for path in sorted(src.rglob("*.tex")):
        text = cl.read(path)
        if "\\documentclass" in text and "\\begin{document}" in text:
            return path
    raise FileNotFoundError(preferred)


def collect_macros(text: str) -> tuple[dict[str, str], dict[str, tuple[int, str]]]:
    zero: dict[str, str] = {}
    one: dict[str, tuple[int, str]] = {}
    for match in re.finditer(
        r"\\(?:re)?newcommand\*?\{?\\([A-Za-z]+)\}?(?:\[(\d+)\])?\{",
        text,
    ):
        name = match.group(1)
        arity = int(match.group(2) or "0")
        body, _ = cl.take_group(text, match.end() - 1)
        if arity == 0:
            zero[name] = body
        elif arity == 1:
            one[name] = (1, body)
    for match in re.finditer(r"\\def\\([A-Za-z]+)\s*\{", text):
        name = match.group(1)
        body, _ = cl.take_group(text, match.end() - 1)
        zero.setdefault(name, body)
    for match in re.finditer(r"\\DeclareMathOperator\*?\{\\([A-Za-z]+)\}\{([^}]*)\}", text):
        zero[match.group(1)] = "\\mathrm{" + match.group(2) + "}"
    return zero, one


def apply_one_arg(text: str, macros: dict[str, tuple[int, str]]) -> str:
    for name, (_arity, body) in macros.items():
        def repl(opt, args, body=body):
            return body.replace("#1", args[0])

        text = cl.replace_cmd(text, name, 1, repl)
    return text


def first_command(text: str, name: str) -> str:
    token = "\\" + name
    i = text.find(token)
    while i >= 0:
        after = i + len(token)
        if after < len(text) and text[after].isalpha():
            i = text.find(token, after)
            continue
        opt, pos = cl.take_optional(text, after)
        arg, _ = cl.take_group(text, pos)
        if arg:
            return arg
        i = text.find(token, after)
    return ""


def all_commands(text: str, name: str) -> list[str]:
    token = "\\" + name
    out = []
    i = 0
    while True:
        j = text.find(token, i)
        if j < 0:
            break
        after = j + len(token)
        if after < len(text) and text[after].isalpha():
            i = after
            continue
        opt, pos = cl.take_optional(text, after)
        arg, end = cl.take_group(text, pos)
        if arg:
            out.append(arg)
        i = max(end, after)
    return out


def env_body(text: str, name: str) -> str:
    m = re.search(rf"\\begin\{{{name}\}}", text)
    if not m:
        return ""
    end = text.find("\\end{" + name + "}", m.end())
    if end < 0:
        return text[m.end() :]
    return text[m.end() : end]


def clean_meta(text: str, macros: dict[str, str]) -> str:
    text = cl.expand_macros(text, macros)
    text = cl.replace_cmd(text, "thanks", 1, lambda opt, args: "")
    text = cl.replace_cmd(text, "footnote", 1, lambda opt, args: "")
    text = re.sub(r"\$\^\{?[^$]*\}\$?", "", text)
    text = text.replace("\\\\", " ").replace("~", " ").replace("\\,", " ")
    text = cl.convert_inline(text.replace("\n", " "), macros)
    text = re.sub(r"\s+", " ", text).strip(" ,;")
    return text


class BatchFigures(cl.Figures):
    def resolve(self, spec: str) -> Path | None:
        path = super().resolve(spec)
        if path is not None and path.is_dir():
            return None
        return path

    def raster(self, spec: str) -> Image.Image:
        path = self.resolve(spec)
        if path is None:
            self.notes.append(f"missing figure {spec}")
            return Image.new("RGB", (640, 360), "white")
        suffix = path.suffix.lower()
        if suffix in {".eps", ".ps"}:
            tmp = self.dest / ("_e_" + cl.sanitize_id(path.stem) + ".png")
            subprocess.run(
                [
                    "gs",
                    "-dSAFER",
                    "-dBATCH",
                    "-dNOPAUSE",
                    "-dEPSCrop",
                    "-sDEVICE=png16m",
                    "-r144",
                    f"-sOutputFile={tmp}",
                    str(path),
                ],
                check=False,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )
            if tmp.exists():
                im = Image.open(tmp).convert("RGB")
                tmp.unlink(missing_ok=True)
                return cl.limit_image(im)
            self.notes.append(f"eps convert failed {spec}")
            return Image.new("RGB", (640, 360), "white")
        if suffix == ".pdf":
            # Keep a PNG copy for the manuscript. TyPiSet can also read PDF,
            # but a bounded raster stays inside the 8 MiB RGB budget.
            return super().raster(spec)
        try:
            return super().raster(spec)
        except Exception:
            self.notes.append(f"raster failed {spec}")
            return Image.new("RGB", (640, 360), "white")


THEOREM_ENVS = {
    "theorem": "theorem",
    "thm": "theorem",
    "lemma": "lemma",
    "lmm": "lemma",
    "proposition": "proposition",
    "prop": "proposition",
    "corollary": "corollary",
    "definition": "definition",
    "dfn": "definition",
    "example": "example",
    "ex": "example",
    "assumption": "assumption",
    "remark": "remark",
    "question": "remark",
    "open": "remark",
}


def convert_theorem(kind: str, block: str, macros: dict[str, str], figs: BatchFigures, index: int) -> str:
    opt = None
    m = re.match(rf"\\begin\{{{kind}\}}", block)
    rest = block[m.end() :] if m else block
    opt, pos = cl.take_optional(rest, 0)
    body = rest[pos:]
    body = re.sub(rf"\\end\{{{kind}\}}\s*$", "", body)
    title = cl.convert_inline(opt, macros) if opt else kind.capitalize()
    lab = ""
    labels = re.findall(r"\\label\{([^}]+)\}", body)
    if labels:
        lab = cl.sanitize_id(labels[0])
    inner = convert_rich(body, macros, figs)
    cmd = THEOREM_ENVS.get(kind, "theorem")
    head = f"@{cmd} #{lab} {title}" if lab else f"@{cmd} {title}"
    indented = "\n".join(("  " + line if line.strip() else "") for line in inner.splitlines())
    return head + "\n" + indented + "\n"


def convert_proof(block: str, macros: dict[str, str], figs: BatchFigures) -> str:
    m = re.match(r"\\begin\{proof\}", block)
    rest = block[m.end() :] if m else block
    opt, pos = cl.take_optional(rest, 0)
    body = rest[pos:]
    body = re.sub(r"\\end\{proof\}\s*$", "", body)
    inner = convert_rich(body, macros, figs)
    head = "@proof " + (cl.convert_inline(opt, macros) if opt else "")
    indented = "\n".join(("  " + line if line.strip() else "") for line in inner.splitlines())
    return head.rstrip() + "\n" + indented + "\n"


def convert_algorithm(block: str, macros: dict[str, str], index: int) -> str:
    cap = ""
    m = re.search(r"\\caption\{", block)
    if m:
        cap, _ = cl.take_group(block, m.end() - 1)
        cap = cl.convert_inline(cap.replace("\n", " "), macros)
    lab = ""
    labels = re.findall(r"\\label\{([^}]+)\}", block)
    if labels:
        lab = cl.sanitize_id(labels[0])
    else:
        lab = f"alg-{index}"
    lines = []
    for raw in block.splitlines():
        line = raw.strip()
        if not line or line.startswith("\\begin") or line.startswith("\\end") or line.startswith("\\caption") or line.startswith("\\label"):
            continue
        line = re.sub(r"\\(?:KwIn|KwInput|Input|Require)\{([^}]*)\}", r"in: \1", line)
        line = re.sub(r"\\(?:KwOut|KwOutput|Output|Ensure)\{([^}]*)\}", r"out: \1", line)
        line = re.sub(r"\\(?:State|STATE)\b", "", line)
        line = cl.convert_inline(line, macros)
        line = line.replace("#", "")
        if line:
            lines.append(line)
    if not lines:
        lines = ["Converted algorithm body."]
    body = "\n".join(lines)
    return f":::code {cap or 'Algorithm'} #{lab}\n{body}\n:::\n"


def convert_rich(text: str, macros: dict[str, str], figs: BatchFigures | None) -> str:
    text = cl.expand_macros(text, macros)
    parts: list[str] = []
    pos = 0
    env = re.compile(
        r"\\begin\{(figure\*?|table\*?|itemize|enumerate|equation\*?|align\*?|verbatim|lstlisting|"
        r"tcolorbox|quote|displaymath|theorem|thm|lemma|lmm|proposition|prop|corollary|"
        r"definition|dfn|example|ex|assumption|remark|question|open|proof|algorithm\*?|"
        r"algorithm2e)\}"
    )
    fig_i = 0
    alg_i = 0
    while True:
        m = env.search(text, pos)
        if not m:
            parts.append(("text", text[pos:]))
            break
        if m.start() > pos:
            parts.append(("text", text[pos : m.start()]))
        name = m.group(1)
        end = text.find("\\end{" + name + "}", m.end())
        if end < 0:
            parts.append(("text", text[m.start() :]))
            break
        block = text[m.start() : end + len("\\end{" + name + "}")]
        parts.append((name, block))
        pos = end + len("\\end{" + name + "}")

    out: list[str] = []
    for kind, chunk in parts:
        if kind == "text":
            out.append(cl.convert_body(chunk, macros, figs))
        elif kind.startswith("figure") and figs is not None:
            fig_i += 1
            out.append(cl.convert_figure(chunk, macros, figs, kind.endswith("*"), fig_i))
        elif kind.startswith("table"):
            out.append(cl.convert_table(chunk, macros, kind.endswith("*")))
        elif kind in THEOREM_ENVS and figs is not None:
            fig_i += 1
            out.append(convert_theorem(kind, chunk, macros, figs, fig_i))
        elif kind == "proof" and figs is not None:
            out.append(convert_proof(chunk, macros, figs))
        elif kind.startswith("algorithm"):
            alg_i += 1
            out.append(convert_algorithm(chunk, macros, alg_i))
        elif kind in ("itemize", "enumerate", "equation", "equation*", "align", "align*", "verbatim", "lstlisting", "tcolorbox", "quote", "displaymath"):
            out.append(cl.convert_body(chunk, macros, figs))
        else:
            out.append(cl.convert_body(chunk, macros, figs))
    return "\n".join(p for p in out if p and p.strip())


def strip_preamble_commands(body: str) -> str:
    body = re.sub(r"\\maketitle\b", "", body)
    body = re.sub(r"\\begin\{frontmatter\}|\\end\{frontmatter\}", "", body)
    body = re.sub(r"\\begin\{abstract\}.*?\\end\{abstract\}", "", body, flags=re.S)
    body = re.sub(r"\\begin\{IEEEkeywords\}.*?\\end\{IEEEkeywords\}", "", body, flags=re.S)
    body = re.sub(r"\\begin\{keyword\}.*?\\end\{keyword\}", "", body, flags=re.S)
    for cmd, arity in (
        ("title", 1),
        ("author", 1),
        ("affiliation", 1),
        ("affil", 1),
        ("email", 1),
        ("ead", 1),
        ("date", 1),
        ("thanks", 1),
        ("keywords", 1),
        ("pacs", 1),
        ("subjclass", 1),
    ):
        body = cl.replace_cmd(body, cmd, arity, lambda opt, args: "")
    body = re.sub(r"\\bibliographystyle\{[^}]+\}", "", body)
    body = re.sub(r"\\bibliography\{[^}]+\}", "", body)
    body = re.sub(r"\\printbibliography\b", "", body)
    body = body.replace("\\appendix", "\n\\section{Appendix}\n")
    body = body.replace("\\onecolumn", "").replace("\\twocolumn", "").replace("\\clearpage", "")
    body = body.replace("\\newpage", "").replace("\\bigskip", "").replace("\\medskip", "")
    return body


def find_bibs(src: Path) -> list[Path]:
    return sorted({p for p in src.rglob("*.bib") if p.is_file()})


def cited_keys(text: str) -> set[str]:
    keys = set()
    for match in re.finditer(r"\\cite[a-zA-Z]*\*?\{([^}]+)\}", text):
        for key in match.group(1).split(","):
            key = key.strip()
            if key:
                keys.add(key)
    return keys


def bib_keys(text: str) -> set[str]:
    return set(re.findall(r"@\w+\s*\{\s*([^,\s]+)\s*,", text, flags=re.I))


def bib_from_bbl(text: str) -> str:
    entries = []
    parts = re.split(r"\\bibitem(?:\[[^\]]*\])?\{([^}]+)\}", text)
    for i in range(1, len(parts), 2):
        key = re.sub(r"[^A-Za-z0-9_:-]", "", parts[i]) or f"ref{i}"
        body = re.sub(r"\s+", " ", parts[i + 1])
        body = re.sub(r"\\[A-Za-z]+\*?", " ", body)
        body = body.replace("{", "").replace("}", "").replace("~", " ").strip()
        year_m = re.search(r"(19|20)\d{2}", body)
        year = year_m.group(0) if year_m else "2024"
        author = re.sub(r"[^A-Za-z0-9 ,.'-]", " ", body.split(".")[0]).strip() or "Unknown"
        title = (body[:180] or key).replace("{", "").replace("}", "")
        entries.append(f"@misc{{{key},\n  author={{{author}}},\n  title={{{title}}},\n  year={{{year}}}\n}}\n")
    return "\n".join(entries)


def light_sanitize_bib(text: str) -> str:
    text = text.replace("year={n.d.}", "year={2024}").replace("year = {n.d.}", "year={2024}")
    text = re.sub(r"year\s*=\s*\{n\.d\.\}", "year={2024}", text, flags=re.I)
    return text


def write_bib(src: Path, dest: Path, cited: set[str], body: str) -> None:
    chunks = [cl.read(path) for path in find_bibs(src)]
    text = "\n".join(chunks)
    if not text.strip():
        bbls = sorted(src.rglob("*.bbl"))
        if bbls:
            text = bib_from_bbl(cl.read(bbls[0]))
        else:
            # Numbered reference lists, as in some camera-ready sources.
            numbered = re.findall(r"^\[(\d+)\]\s+(.+)$", body, flags=re.M)
            entries = []
            for num, line in numbered:
                year_m = re.search(r"(19|20)\d{2}", line)
                year = year_m.group(0) if year_m else "2024"
                author = line.split(".")[0][:80] or "Unknown"
                title = line[:180]
                entries.append(
                    f"@misc{{ref{num},\n  author={{{author}}},\n  title={{{title}}},\n  year={{{year}}}\n}}\n"
                )
            text = "\n".join(entries)
    text = light_sanitize_bib(text)
    if cited:
        kept = []
        for chunk in re.split(r"(?=@\w+\s*\{)", text):
            if not chunk.strip():
                continue
            if chunk.lstrip().lower().startswith(("@string", "@preamble", "@comment")):
                kept.append(chunk)
                continue
            m = re.match(r"@\w+\s*\{\s*([^,\s]+)\s*,", chunk)
            if m and m.group(1) in cited:
                kept.append(chunk)
        if kept:
            text = "".join(kept)
    have = bib_keys(text)
    stubs = []
    for key in sorted(cited - have):
        safe = re.sub(r"[^A-Za-z0-9_:-]", "", key) or "missing"
        stubs.append(
            f"@misc{{{safe},\n  author={{Unknown}},\n  title={{{key}}},\n  year={{2024}}\n}}\n"
        )
    dest.write_text(text + "\n" + "\n".join(stubs), encoding="utf-8")


def copy_style(dest: Path, style: str) -> str:
    dest.mkdir(parents=True, exist_ok=True)
    if style in {"acm", "ieee", "twocol"}:
        shutil.copy(STYLES / "_conference.scss", dest / "_conference.scss")
    name = {"acm": "acm.scss", "ieee": "ieee.scss", "twocol": "twocol.scss", "single": "single.scss"}[style]
    shutil.copy(STYLES / name, dest / "paper.scss")
    return "paper.scss"


def convert_one(spec: dict) -> dict:
    src_root = ROOT / spec["id"] / "src"
    main = find_main(src_root, spec["main"])
    dest = OUT / spec["slug"]
    if dest.exists():
        shutil.rmtree(dest)
    dest.mkdir(parents=True)
    figs = BatchFigures(src_root, dest / "figures")
    raw = cl.read(main)
    raw = cl.flatten_inputs(raw, main.parent, src_root)
    raw = cl.strip_comments(raw)
    zero, one = collect_macros(raw)
    raw = apply_one_arg(raw, one)
    raw = cl.expand_macros(raw, zero)
    if "\\begin{document}" in raw:
        body = raw.split("\\begin{document}", 1)[1]
    else:
        body = raw
    if "\\end{document}" in body:
        body = body.split("\\end{document}", 1)[0]
    body = cl.drop_env(body, "comment")
    title = clean_meta(first_command(raw, "title") or spec["slug"], zero)
    authors = []
    for block in all_commands(raw, "author"):
        pieces = re.split(r"\\And\b|\\AND\b", block)
        for piece in pieces:
            name = piece.split("\\\\", 1)[0]
            name = clean_meta(name, zero)
            if name and name.lower() not in {"author name"}:
                authors.append(name)
    if not authors:
        name = first_command(raw, "name")
        if name:
            name = clean_meta(name, zero)
            authors = [p for p in re.split(r"\s{2,}", name) if p]
    if not authors:
        authors = ["Unknown"]
    affils = [clean_meta(a, zero) for a in all_commands(raw, "affiliation") + all_commands(raw, "affil")]
    affils = [a for a in affils if a]
    abstract = env_body(body, "abstract") or first_command(raw, "abstract")
    abstract = clean_meta(abstract, zero) if abstract else ""
    keywords = env_body(body, "IEEEkeywords") or env_body(body, "keyword") or first_command(raw, "keywords")
    keywords = clean_meta(keywords, zero) if keywords else ""
    cited = cited_keys(body)
    body = strip_preamble_commands(body)
    converted = convert_rich(body, zero, figs)
    converted = converted.replace("\x00", "")
    bylines = []
    for i, name in enumerate(authors):
        bylines.append(f"@author {name}")
        if i < len(affils):
            bylines.append(f"@affiliation {affils[i]}")
        elif affils:
            bylines.append(f"@affiliation {affils[0]}")
    cite = "@cite-style author-year\n" if spec["style"] == "acm" else ""
    md = [
        "@import figures",
        "@import tables",
        "@import listings",
        "@article",
        cite.rstrip(),
        f"# {title}",
        *bylines,
    ]
    if abstract:
        md.append(f"@abstract {abstract}")
    if keywords:
        md.append(f"@keywords {keywords}")
    md.append("")
    md.append(converted)
    (dest / "paper.md").write_text("\n".join(line for line in md if line is not None) + "\n", encoding="utf-8")
    write_bib(src_root, dest / "references.bib", cited, body)
    figs.fit_budget()
    copy_style(dest, spec["style"])
    notes = figs.notes[:]
    (dest / "CONVERT_NOTES.txt").write_text("\n".join(notes) + ("\n" if notes else ""), encoding="utf-8")
    notice = (
        f"# Source\n\n"
        f"Converted from arXiv:{spec['id']}.\n\n"
        f"- Title: {title}\n"
        f"- Venue/class: {spec['venue']}\n"
        f"- Preprint: https://arxiv.org/abs/{spec['id']}\n"
        f"- License: {spec['license']}\n\n"
        f"The Markdown, figures and bibliography in this directory are a format conversion of that paper.\n"
    )
    (dest / "NOTICE.md").write_text(notice, encoding="utf-8")
    return {
        "id": spec["id"],
        "slug": spec["slug"],
        "title": title,
        "authors": authors,
        "style": spec["style"],
        "notes": notes,
        "figures": len(list((dest / "figures").glob("*"))),
        "chars": len(converted),
    }


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    report = []
    for spec in PAPERS:
        print("convert", spec["id"], flush=True)
        try:
            info = convert_one(spec)
            report.append(info)
            print("  ok", info["title"][:70], "figs", info["figures"], "notes", info["notes"][:4], flush=True)
        except Exception as exc:
            print("  FAIL", spec["id"], type(exc).__name__, exc, flush=True)
            report.append({"id": spec["id"], "error": str(exc)})
    (OUT / "convert-report.json").write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
