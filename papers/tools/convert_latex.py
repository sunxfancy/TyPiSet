#!/usr/bin/env python3
"""Convert the selected ACM and IEEE LaTeX papers into TyPiSet manuscripts.

The converter keeps the original prose, citations, tables and figures. It
rewrites only the markup that TyPiSet Markdown can represent. Unsupported
publisher chrome is dropped and recorded later in the layout comparison.
"""

from __future__ import annotations

import argparse
import io
import re
import shutil
import subprocess
from pathlib import Path

from PIL import Image, ImageChops

if __package__:
    from .latex_items import item_ordinal, resolve_item_refs
else:
    from latex_items import item_ordinal, resolve_item_refs

Image.MAX_IMAGE_PIXELS = None

ROOT = Path("/tmp/papers")
OUT = Path("/workspace/papers")
# Each decoded image may use at most 8 MiB of RGB. The document budget is 192 MiB.
PER_IMAGE = 8_000_000
BUDGET = 180_000_000


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8", errors="replace")


def strip_comments(text: str) -> str:
    out = []
    for line in text.splitlines():
        # Comment-only lines disappear in TeX. A real blank line ends a paragraph.
        if line.lstrip().startswith("%"):
            continue
        buf = []
        i = 0
        while i < len(line):
            ch = line[i]
            if ch == "\\" and i + 1 < len(line):
                buf.append(line[i : i + 2])
                i += 2
                continue
            if ch == "%":
                break
            buf.append(ch)
            i += 1
        out.append("".join(buf).rstrip())
    return "\n".join(out)


def drop_env(text: str, name: str) -> str:
    pattern = re.compile(rf"\\begin\{{{name}\}}.*?\\end\{{{name}\}}", re.S)
    return pattern.sub("", text)


def take_group(text: str, start: int) -> tuple[str, int]:
    while start < len(text) and text[start].isspace():
        start += 1
    if start >= len(text) or text[start] != "{":
        return "", start
    depth = 0
    i = start
    while i < len(text):
        if text[i] == "\\" and i + 1 < len(text):
            i += 2
            continue
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[start + 1 : i], i + 1
        i += 1
    return text[start + 1 :], len(text)


def take_optional(text: str, start: int) -> tuple[str | None, int]:
    while start < len(text) and text[start].isspace():
        start += 1
    if start >= len(text) or text[start] != "[":
        return None, start
    # LaTeX optional arguments end at the first unbraced closing bracket.
    i = start + 1
    while i < len(text):
        if text[i] == "\\":
            i += 2
        elif text[i] == "{":
            _, i = take_group(text, i)
        elif text[i] == "]":
            return text[start + 1 : i], i + 1
        else:
            i += 1
    return text[start + 1 :], len(text)


def replace_cmd(text: str, name: str, arity: int, fn) -> str:
    token = "\\" + name
    out = []
    i = 0
    while True:
        j = text.find(token, i)
        if j < 0:
            out.append(text[i:])
            break
        after = j + len(token)
        if after < len(text) and text[after].isalpha():
            out.append(text[i:after])
            i = after
            continue
        out.append(text[i:j])
        pos = after
        opt, pos2 = take_optional(text, pos)
        args = []
        pos = pos2 if opt is not None else pos
        ok = True
        for _ in range(arity):
            arg, pos = take_group(text, pos)
            if arg == "" and (pos >= len(text) or text[pos - 1] != "}"):
                ok = False
                break
            args.append(arg)
        if not ok:
            out.append(token)
            i = after
            continue
        out.append(fn(opt, args))
        i = pos
    return "".join(out)


def sanitize_id(label: str) -> str:
    label = label.strip().replace(":", "-").replace("/", "-")
    # Distinguish e.g. the primal D_=, D_+ and dual D_=* equation labels.
    label = re.sub(r"[^A-Za-z0-9_.\s-]", lambda m: f"-u{ord(m[0]):x}-", label)
    label = re.sub(r"\s+", "-", label)
    label = re.sub(r"-{2,}", "-", label).strip("-")
    return (label or "item")[:96]


def expand_macros(text: str, macros: dict[str, str]) -> str:
    if not macros:
        return text
    # Resolve aliases independently of declaration order. Reject recursive
    # references and bound the size of expanded definitions.
    token = re.compile(r"\\([A-Za-z]+|.)")
    resolved = {}

    def resolve(name, stack):
        if name in stack:
            raise ValueError(f"Recursive macro {name}")
        if name not in macros:
            return "\\" + name
        if name not in resolved:
            if len(stack) >= 64:
                raise ValueError("Macro nesting exceeds 64 levels")
            definition = macros[name]
            size = len(token.sub("", definition))
            if size > 65536:
                raise ValueError(f"Macro {name} exceeds 65536 characters")

            def substitute(match):
                nonlocal size
                value = resolve(match[1], stack + (name,))
                size += len(value)
                if size > 65536:
                    raise ValueError(f"Macro {name} expands beyond 65536 characters")
                return value

            resolved[name] = token.sub(substitute, definition)
        return resolved[name]

    return token.sub(lambda m: resolve(m[1], ()), text)


def flatten_inputs(text: str, base: Path, root: Path | None = None) -> str:
    root = root or base
    text = strip_comments(text)

    def locate(rel: str) -> Path | None:
        names = [rel] if rel.endswith(".tex") else [rel, rel + ".tex"]
        for folder in (base, root):
            for name in names:
                path = folder / name
                if path.is_file():
                    return path
        return None

    def repl(match: re.Match) -> str:
        path = locate(match.group(1))
        if path is None:
            return ""
        return flatten_inputs(read(path), path.parent, root)

    text = re.sub(r"\\(?:input|include)\{([^}]+)\}", repl, text)
    return text


def choose_if(text: str, name: str, truth: bool) -> str:
    token_if = "\\if" + name
    out = []
    i = 0
    while True:
        j = text.find(token_if, i)
        if j < 0:
            out.append(text[i:])
            break
        out.append(text[i:j])
        k = j + len(token_if)
        depth = 1
        else_at = None
        p = k
        while p < len(text) and depth:
            if text.startswith("\\if", p) and (p + 3 >= len(text) or not text[p + 3].isspace()):
                # nested \if... but skip \iffalse-like only when a command
                m = re.match(r"\\if[A-Za-z]+", text[p:])
                if m and m.group(0) != "\\fi":
                    depth += 1
                    p += len(m.group(0))
                    continue
            if text.startswith("\\fi", p) and (p + 3 == len(text) or not text[p + 3].isalpha()):
                depth -= 1
                if depth == 0:
                    body = text[k:p]
                    if else_at is not None:
                        yes, no = body[: else_at - k], body[else_at - k + 5 :]
                    else:
                        yes, no = body, ""
                    out.append(yes if truth else no)
                    i = p + 3
                    # TeX consumes spaces and one line end after a control word.
                    i += re.match(r"[ \t]*\n?", text[i:]).end()
                    break
                p += 3
                continue
            if depth == 1 and text.startswith("\\else", p) and else_at is None:
                else_at = p
            p += 1
        else:
            out.append(text[j:])
            break
    return "".join(out)


class Figures:
    def __init__(self, src: Path, dest: Path, *, column_fraction: float | None = None):
        if column_fraction is not None and not 0 < column_fraction <= 1:
            raise ValueError("column_fraction must be in (0, 1]")
        self.column_fraction = column_fraction
        self.src = src
        self.dest = dest
        self.dest.mkdir(parents=True, exist_ok=True)
        self.cache: dict[str, Path] = {}
        self.notes: list[str] = []

    def resolve(self, spec: str) -> Path | None:
        spec = spec.strip()
        candidates = [self.src / spec]
        stem = self.src / spec
        for ext in (".pdf", ".png", ".jpg", ".jpeg", ".PNG", ".JPG"):
            candidates.append(Path(str(stem) + ext))
        for path in candidates:
            if path.exists():
                return path
        # Bundles authored on case-insensitive filesystems may differ in case.
        if stem.parent.is_dir():
            matches = [p for p in stem.parent.iterdir()
                       if p.name.casefold() == stem.name.casefold() and p.is_file()]
            if len(matches) == 1:
                return matches[0]
        # graphicspath-style search
        name = Path(spec).name
        for folder in (self.src, self.src / "figures", self.src / "Figures", self.src / "Data", self.src / "figs"):
            for ext in ("", ".pdf", ".png", ".jpg", ".jpeg"):
                path = folder / (name + ext if ext and not name.lower().endswith(ext) else name)
                if path.exists():
                    return path
                path = folder / name
                if path.exists():
                    return path
        return None

    def raster(self, spec: str) -> Image.Image:
        path = self.resolve(spec)
        if path is None:
            self.notes.append(f"missing figure {spec}")
            return Image.new("RGB", (640, 360), "white")
        if path.suffix.lower() == ".eps":
            result = subprocess.run(
                ["gs", "-q", "-dSAFER", "-dBATCH", "-dNOPAUSE", "-dEPSCrop",
                 "-sDEVICE=png16m", "-r144", "-sOutputFile=-", "-f", str(path.resolve())],
                check=True, stdout=subprocess.PIPE, timeout=60)
            with Image.open(io.BytesIO(result.stdout)) as source:
                return limit_image(source.convert("RGB"))
        if path.suffix.lower() == ".pdf":
            if not shutil.which("pdftoppm"):
                import pymupdf

                # Like pdftoppm -cropbox, render only the visible first page.
                with pymupdf.open(path) as doc:
                    pix = doc[0].get_pixmap(dpi=140, colorspace=pymupdf.csRGB, alpha=False)
                    return limit_image(Image.frombytes("RGB", (pix.width, pix.height), pix.samples))
            tmp = self.dest / ("_r_" + sanitize_id(path.stem))
            subprocess.run(
                ["pdftoppm", "-cropbox", "-png", "-r", "140", "-f", "1", "-l", "1", str(path), str(tmp)],
                check=True,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
            )
            png = Path(str(tmp) + "-1.png")
            im = Image.open(png).convert("RGB")
            png.unlink(missing_ok=True)
            return limit_image(im)
        with Image.open(path) as source:
            # The book stores opaque RGB. Composite transparent pixels on
            # paper before scaling so hidden colors cannot bleed into edges.
            if "A" in source.getbands() or "transparency" in source.info:
                rgba = source.convert("RGBA")
                paper = Image.new("RGB", source.size, "white")
                paper.paste(rgba, mask=rgba.getchannel("A"))
                return limit_image(paper)
            return limit_image(source.convert("RGB"))

    def save(self, image: Image.Image, name: str) -> str:
        path = self.dest / name
        # Composing panels can exceed the budget even if each input fits.
        limit_image(image, max_side=8192).save(path, format="PNG", optimize=True)
        self.cache[name] = path
        return f"figures/{name}"

    def fit_budget(self) -> None:
        files = sorted(self.dest.glob("*.png"))
        total = 0
        sizes = []
        for path in files:
            im = Image.open(path)
            total += im.size[0] * im.size[1] * 3
            sizes.append((path, im.size))
        if total <= BUDGET:
            return
        scale = (BUDGET / total) ** 0.5
        self.notes.append(
            f"figures scaled by {scale:.3f} to stay within the 8 MiB decoded RGB budget "
            f"({total} bytes before scaling)"
        )
        for path, (w, h) in sizes:
            im = Image.open(path).convert("RGB")
            nw, nh = max(32, int(w * scale)), max(32, int(h * scale))
            im.resize((nw, nh), Image.Resampling.LANCZOS).save(path, format="PNG", optimize=True)


def limit_image(image: Image.Image, max_side: int = 1800) -> Image.Image:
    w, h = image.size
    scale = min(1.0, max_side / max(w, h))
    if w * h * 3 > PER_IMAGE:
        scale = min(scale, (PER_IMAGE / (w * h * 3)) ** 0.5)
    if scale < 1:
        image = image.resize((max(1, int(w * scale)), max(1, int(h * scale))), Image.Resampling.LANCZOS)
    return image


def compose_row(images: list[Image.Image], gap: int = 12) -> Image.Image:
    height = max(im.height for im in images)
    resized = []
    for im in images:
        if im.height != height:
            w = max(1, int(im.width * height / im.height))
            im = im.resize((w, height), Image.Resampling.LANCZOS)
        resized.append(im)
    width = sum(im.width for im in resized) + gap * (len(resized) - 1)
    canvas = Image.new("RGB", (width, height), "white")
    x = 0
    for im in resized:
        canvas.paste(im, (x, 0))
        x += im.width + gap
    return canvas


def compose_grid(images: list[Image.Image], cols: int) -> Image.Image:
    rows = []
    for i in range(0, len(images), cols):
        rows.append(compose_row(images[i : i + cols]))
    width = max(r.width for r in rows)
    height = sum(r.height for r in rows) + 12 * (len(rows) - 1)
    canvas = Image.new("RGB", (width, height), "white")
    y = 0
    for row in rows:
        canvas.paste(row, (0, y))
        y += row.height + 12
    return canvas


SUBFIGURE_RE = re.compile(r"\\begin\{subfigure\}(.*?)\\end\{subfigure\}", re.S)
INCLUDE_RE = re.compile(r"\\includegraphics(?:\[[^\]]*\])?\{([^}]+)\}")


def extract_graphics(block: str) -> list[tuple[str, str]]:
    """Return (path, subcaption) pairs in source order."""
    items = []
    # Read each panel separately so nested braces in math captions survive
    # and a missing caption cannot consume the next panel's caption.
    for panel in SUBFIGURE_RE.findall(block):
        images = INCLUDE_RE.findall(panel)
        caption = re.search(r"\\caption\s*\{", panel)
        sub = take_group(panel, caption.end() - 1)[0] if caption and len(images) == 1 else ""
        items.extend((path, sub) for path in images)
    if items:
        return items
    # IEEE subfigure/subfloat: \subfigure[caption]{...\includegraphics...}
    for match in re.finditer(
        r"\\(?:subfigure|subfloat)\[(.*?)\]\s*\{(.*?)\}",
        block,
        re.S,
    ):
        graphics = INCLUDE_RE.findall(match.group(2))
        for g in graphics:
            items.append((g, match.group(1)))
    if items:
        return items
    return [(g, "") for g in INCLUDE_RE.findall(block)]


def case_operator_style(tex: str) -> str:
    """Keep large operators in ordinary cases at text size, as in amsmath."""
    if r"\begin{cases}" not in tex:
        return tex
    # Change only a leading operator in a cell. Explicit styles and
    # operators nested in a script or fraction retain their own sizing.
    def style(match):
        cells = re.sub(r"(^|\\\\|&)(\s*)(\\(?:sum|prod|coprod|bigcap|bigcup|bigoplus|bigotimes))(?![A-Za-z])",
                       r"\1\2\\textstyle\3", match[1])
        return r"\begin{cases}" + cells + r"\end{cases}"

    return re.sub(r"\\begin\{cases\}((?:(?!\\(?:begin|end)\{).)*)\\end\{cases\}",
                  style, tex, flags=re.S)


def normalize_math_commands(tex: str) -> str:
    """Map formatting aliases and numeric literals to supported math commands."""
    def number(match):
        base, exponent = match.groups()
        return base if exponent is None else base + r"\times 10^{" + exponent + "}"

    tex = case_operator_style(tex)
    tex = re.sub(r"\\(?:bm|bold)\b", r"\\boldsymbol", tex)
    tex = re.sub(r"\\emph\b", r"\\mathit", tex)
    tex = re.sub(r"\\qedhere\b", r"\\square", tex)
    tex = re.sub(r"\\(big|Big|bigg|Bigg)m\b", r"\\\1", tex)
    return re.sub(r"\\num\{([+-]?(?:\d+(?:\.\d*)?|\.\d+))(?:[eE]([+-]?\d+))?\}", number, tex)


def expand_year_citations(text: str, definitions: str, bbl: str) -> str:
    """Expand year-only aliases using the compiled natbib labels, including suffixes."""
    aliases = {"citeyearpar"}
    aliases.update(re.findall(r"\\let\s*\\([A-Za-z]+)\s*=?\s*\\citeyearpar\b",
                              strip_comments(definitions)))
    years = {}
    for label, key in re.findall(r"\\bibitem\s*\[(.*?)\]\s*\{([^{}]+)\}", bbl, re.S):
        label = re.sub(r"\{\\natexlab\{([a-z])\}\}", r"\1", label)
        year = re.search(r"\((\d{4}[a-z]?)\)", label)
        if year:
            years[key] = year[1]

    def replace(match):
        keys = [key.strip() for key in match[1].split(",")]
        if not all(key in years for key in keys):
            return match[0]
        return "(" + ", ".join(years[key] for key in keys) + ")"

    return re.sub(r"\\(?:" + "|".join(sorted(aliases)) + r")\s*\{([^{}]+)\}", replace, text)


def break_inline_assignments(body: str) -> str:
    """Allow a line break between independent assignments in an inline tuple."""
    if not (body.startswith("(") and body.endswith(")") and body.count("=") >= 2):
        return body
    # Delimiter commands and style switches may span multiple assignments.
    if re.search(r"\\(?:[{}]|(?:left|right|middle|langle|rangle|begin|end|"
                 r"displaystyle|textstyle|scriptstyle|scriptscriptstyle)\b)", body):
        return body
    pairs = {")": "(", "]": "[", "}": "{"}
    stack = []
    cuts = []
    assigned = False
    for token in re.finditer(r"\\.|[][(){}=,]", body):
        c = token[0]
        if c in "([{":
            stack.append(c)
        elif c in ")]}":
            if not stack or stack.pop() != pairs[c]:
                return body
            if not stack and token.end() != len(body):
                return body
        elif len(stack) == 1:
            if c == "=":
                assigned = True
            elif c == ",":
                if not assigned or not body[token.end()].isspace():
                    return body
                cuts.append(token.end())
                assigned = False
    if stack or not assigned:
        return body
    # Keep each comma on the preceding fragment. The intervening prose
    # space gives the paragraph breaker a legal wrap opportunity.
    return "$ $".join(body[start:end].lstrip() for start, end in
                      zip([0, *cuts], [*cuts, len(body)]))


def convert_inline(text: str, macros: dict[str, str]) -> str:
    text = expand_macros(text, macros)
    slots: list[str] = []
    marker = "\ue000"
    while marker in text:
        marker = chr(ord(marker) + 1)

    def keep(match: re.Match) -> str:
        tex = normalize_math_commands(match.group(0))
        # A space after the opening dollar prevents Markdown math recognition.
        if tex.startswith("$") and not tex.startswith("$$"):
            body = tex[1:-1].strip()
            # Keep the original boundary before a leading relation until
            # inline math can preserve spacing against the preceding prose.
            if body and not re.match(r"\$\s+[<>=]", tex):
                # Preserve an explicit TeX control space before the delimiter.
                if (len(body) - len(body.rstrip("\\"))) % 2 and tex[-2].isspace():
                    body = body[:-1] + r"\space{}"
                tex = "$" + break_inline_assignments(body) + "$"
        slots.append(tex)
        return f"{marker}{len(slots) - 1}{marker}"

    text = re.sub(
        r"\\eqref\s*\{([^{}]+)\}",
        lambda m: r"\eqref{" + sanitize_id(m[1]) + "}", text)
    text = re.sub(
        r"\\eqref\{[^{}]+\}|\\\$|\$\$.*?\$\$|\\\[.*?\\\]|\\\(.*?\\\)|\$(?:\\.|[^$\\])+\$",
        keep, text, flags=re.S)
    text = text.replace("``", '"').replace("''", '"')
    text = text.replace("---", "—").replace("--", "–")
    text = text.replace("~", " ")
    text = re.sub(r"\\space\b", " ", text)
    text = text.replace("\\LaTeX", "LaTeX").replace("\\TeX", "TeX")
    text = text.replace("\\textcopyright", "(c)").replace("\\protect", "")
    text = text.replace("\\discretionary{}{.}{.}", ".")
    text = text.replace("\\%", "%").replace("\\&", "&").replace("\\_", "_").replace("\\#", "#")
    text = text.replace("\\,", " ").replace("\\;", " ").replace("\\!", "")
    text = text.replace("\\ ", " ").replace("\\/", "")
    text = text.replace("\\@", "")
    text = text.replace("\\ldots", "...").replace("\\dots", "...")
    text = text.replace("\\texttimes", "x").replace("\\times", "x")
    text = text.replace("\\degree", " deg")
    text = text.replace("\\copyright", "(c)")
    text = text.replace("\\textbackslash", "\\")
    text = re.sub(r"\\(?:begingroup|endgroup|noindent|centering|hfill|hfil|raggedright|small|footnotesize|large|Large|LARGE|bfseries|itshape|ttfamily|sffamily|protect|xspace)\b", "", text)
    text = re.sub(r"\\(?:vspace|hspace|vskip)\*?\{[^}]*\}", "", text)
    text = re.sub(r"\\\\(?:\[[^\]]*\])?", " ", text)
    text = text.replace("\\&", "&")

    def cite(opt, args):
        keys = [k.strip() for k in args[0].split(",") if k.strip()]
        # A locator on a single reference maps directly to the citation
        # group's page syntax. Never assign a shared note to just one key.
        if len(keys) == 1 and opt:
            page = re.fullmatch(r"\s*(p{1,2})\.\s*([1-9]\d{0,6})(?:\s*[-–]\s*([1-9]\d{0,6}))?\s*", opt)
            if page:
                unit, first, last = page.groups()
                if unit == "p" and not last:
                    return f"[@{keys[0]}, p. {first}]"
                if unit == "pp" and last and int(last) > int(first):
                    return f"[@{keys[0]}, pp. {first}-{last}]"
        return "[" + "; ".join("@" + k for k in keys) + "]"

    for cmd in ("cite", "citep", "citet", "Citep", "Citet"):
        text = replace_cmd(text, cmd, 1, cite)

    def ref(opt, args):
        return "[#" + sanitize_id(args[0]) + "]"

    text = replace_cmd(text, "hyperref", 1, lambda opt, args: args[0])
    for cmd in ("ref", "autoref", "cref", "Cref", "subref", "pageref"):
        text = replace_cmd(text, cmd, 1, ref)

    def href(opt, args):
        url, label = args[0].strip(), convert_inline(args[1], {})
        if url.startswith("https://doi.org/"):
            return label if label else url
        allowed = (
            url.startswith("https://github.com/")
            or url.startswith("https://gitlab.com/")
            or url.startswith("https://zenodo.org/records/")
            or url.startswith("https://arxiv.org/abs/")
            or url.startswith("https://arxiv.org/pdf/")
        )
        if allowed and "[" not in label and "]" not in label:
            return f"[{label}]({url})"
        return f"{label} ({url})" if label and label != url else url

    text = replace_cmd(text, "href", 2, href)
    text = replace_cmd(text, "url", 1, lambda opt, args: args[0])
    text = replace_cmd(text, "texttt", 1, lambda opt, args: args[0])
    text = replace_cmd(text, "textrm", 1, lambda opt, args: args[0])
    text = replace_cmd(text, "text", 1, lambda opt, args: args[0])
    text = replace_cmd(text, "mbox", 1, lambda opt, args: args[0])
    text = replace_cmd(text, "mathrm", 1, lambda opt, args: args[0])
    text = re.sub(r"\{\\it\s+([^{}]+)\}", r"\\textit{\1}", text)
    text = replace_cmd(text, "emph", 1, lambda opt, args: "<i>" + args[0] + "</i>" if "<" not in args[0] else args[0])
    text = replace_cmd(text, "textit", 1, lambda opt, args: "<i>" + args[0] + "</i>" if "<" not in args[0] else args[0])
    text = replace_cmd(text, "textbf", 1, lambda opt, args: "<b>" + args[0] + "</b>" if "<" not in args[0] else args[0])
    text = replace_cmd(text, "textsc", 1, lambda opt, args: args[0])
    text = replace_cmd(text, "textls", 1, lambda opt, args: args[0])
    text = replace_cmd(text, "uppercase", 1, lambda opt, args: args[0].upper())
    text = replace_cmd(text, "MakeLowercase", 1, lambda opt, args: args[0].lower())

    # Drop leftover one-argument formatting wrappers.
    for cmd in ("textcolor",):
        text = replace_cmd(text, cmd, 2, lambda opt, args: args[1])

    text = re.sub(r"\\label\{[^}]+\}", "", text)
    text = re.sub(r"\\(?:IEEEraisesectionheading|IEEEPARstart)\{([^}]*)\}\{([^}]*)\}", r"\1\2", text)
    text = text.replace("{", "").replace("}", "")
    text = re.sub(r"[ \t]+", " ", text)
    if slots:
        text = re.sub(rf"{marker}([0-9]+){marker}", lambda m: slots[int(m[1])], text)
    return text.strip()


def convert_math(tex: str) -> str:
    tex = normalize_math_commands(tex)
    tex = tex.replace("\\allowbreak", "")
    tex = tex.replace("\\degree", "^{\\circ}")
    return re.sub(r"\\(label|eqref)\s*\{([^{}]+)\}",
                  lambda m: "\\" + m[1] + "{" + sanitize_id(m[2]) + "}", tex.strip())


def aligned_limits(tex: str) -> str:
    """Make display-style bounds explicit for simple extrema in alignment rows."""
    # The renderer otherwise places these bounds to the right, widening the
    # row and underestimating its descent. Leave script contexts, stacked
    # bounds and explicit placement/style commands to the math renderer.
    depth = 0
    explicit_style = False

    def apply(match: re.Match) -> str:
        nonlocal depth, explicit_style
        token = match[0]
        if token == "{" or token.startswith(r"\begin{"):
            depth += 1
        elif token == "}" or token.startswith(r"\end{"):
            depth -= 1
        elif not depth:
            if token == "&":
                explicit_style = False
            elif token in (r"\textstyle", r"\scriptstyle", r"\scriptscriptstyle"):
                explicit_style = True
            elif token == r"\displaystyle":
                explicit_style = False
            elif not explicit_style and token in (r"\inf", r"\sup", r"\min", r"\max"):
                if re.match(r"\s*_\s*\{(?!\s*\\substack\b)", tex[match.end():]):
                    return token + r"\limits"
        return token

    return re.sub(r"\\(?:begin|end)\{[^{}]+\}|\\(?:[A-Za-z]+|.)|[{}&]", apply, tex)


def convert_align(body: str, starred: bool, gather: bool = False, *, single_number: bool = False, label: str = "",
                  eqnarray: bool = False) -> str:
    rows = []
    start = depth = 0
    axes = []
    # A matrix or a braced subexpression may have its own row breaks.
    for match in re.finditer(r"\\(?:begin|end)\{[^{}]+\}|\\\\\*?(?:\[[^\]]*\])?|\\.|[{}&]", body):
        token = match[0]
        if token.startswith(r"\\") and depth == 0:
            rows.append((body[start:match.start()], axes))
            axes = []
            start = match.end()
        elif token == "&" and depth == 0:
            axes.append(match.start() - start)
        elif token == "{" or token.startswith(r"\begin{"):
            depth += 1
        elif token == "}" or token.startswith(r"\end{"):
            depth -= 1
    rows.append((body[start:], axes))
    # A mapping can be the sole relation. Give the native alignment an
    # explicit axis so its first row has a left operand and is numbered.
    if len(rows) == 1 and not axes and not starred and not gather:
        mapping = re.fullmatch(r"([^{}&=<>\\]+?)\s*(\\mapsto\b.+)", body.strip(), re.S)
        if mapping and mapping[1].strip():
            left = mapping[1].rstrip()
            rows = [(left + " &" + mapping[2], [len(left) + 1])]
    rows = [(row, axes) for row, axes in rows if row.strip()]
    if not rows:
        return ""
    if eqnarray:
        # The middle cell contains the relation. Keep nested matrix axes intact.
        for i, (row, points) in enumerate(rows):
            if len(points) == 2:
                axis = points[1]
                rows[i] = row[:axis] + row[axis + 1:], points[:1]
    # Group left-aligned rows with an annotation column. Keep the quad
    # fallback for the second axis and the display fallback for plain rows.
    leading_axis = len(rows) > 1 and all(
        len(points) == 2 and not row[:points[0]].strip()
        and row[points[0] + 1:points[1]].strip() and row[points[1] + 1:].strip()
        for row, points in rows
    )
    first, first_axes = rows[0]
    lhs = first[:first_axes[0]] if first_axes else first
    lhs = re.sub(r"\\(?:nonumber|notag)\b|\\label\{[^{}]*\}", "", lhs)
    separate = (
        gather or first.lstrip().startswith(r"\begin{") or (not lhs.strip() and not leading_axis)
        or (not leading_axis and any(len(points) > 1 for _, points in rows))
        or (not first_axes and not re.search(r"[=<>]", lhs))
    )
    lines = []
    for index, (row, points) in enumerate(rows):
        if separate or leading_axis:
            for pos in reversed(points if separate else points[1:]):
                row = row[:pos] + (r"\quad " if row[:pos].strip() else "") + row[pos + 1:]
        tex = re.sub(r"[\r\n\t]+", " ", convert_math(row))
        if label and index == len(rows) // 2:
            tex += " " + convert_math(label)
        suppressed = re.search(r"\\(?:nonumber|notag)\b", tex)
        if separate or (len(rows) == 1 and not points and (starred or suppressed)):
            tex = re.sub(r"\\(?:nonumber|notag)\b", " ", tex).strip()
            lines.append("$$\n" + tex + "\n$$")
        else:
            if (starred or (single_number and index != len(rows) // 2)) and not suppressed:
                tex += r" \nonumber"
            lines.append("  " + aligned_limits(tex))
    if lines[0].startswith("$$"):
        return "\n\n".join(lines) + "\n"
    return "@align\n" + "\n".join(lines) + "\n"


def split_cells(row: str) -> list[str]:
    cells, buf, depth = [], [], 0
    i = 0
    while i < len(row):
        ch = row[i]
        if ch == "\\" and i + 1 < len(row):
            buf.append(row[i : i + 2])
            i += 2
            continue
        if ch == "{":
            depth += 1
        elif ch == "}":
            depth = max(0, depth - 1)
        if ch == "&" and depth == 0:
            cells.append("".join(buf))
            buf = []
        else:
            buf.append(ch)
        i += 1
    cells.append("".join(buf))
    return cells


def convert_table(block: str, macros: dict[str, str], wide: bool) -> str:
    cap = ""
    m = re.search(r"\\caption\{", block)
    if m:
        cap, _ = take_group(block, m.end() - 1)
        cap = convert_inline(cap.replace("\n", " "), macros)
    lab = ""
    m = re.search(r"\\label\{([^}]+)\}", block)
    if m:
        lab = sanitize_id(m.group(1))
    if wide and not lab.startswith("wide-"):
        lab = "wide-" + lab
    elif lab and not wide:
        lab = placement_prefix(block) + lab
    block = re.sub(r"\\hspace\*?\{[^{}]*\}", "", block)
    block = replace_cmd(block, "makebox", 1, lambda opt, args: args[0])
    # Some authors use a nested tabular for a multiline column heading.
    stack = []
    body = ""
    for token in re.finditer(r"\\(begin|end)\{tabular(\*?)\}(?:\[[^\]]*\])?", block):
        if token[1] == "begin":
            pos = token.end()
            if token[2]:
                _, pos = take_group(block, pos)
            _, pos = take_group(block, pos)
            stack.append((token.start(), pos, []))
        elif stack:
            opening, start, nested = stack.pop()
            body = block[start:token.start()]
            for left, right, title in reversed(nested):
                body = body[:left-start] + title + body[right-start:]
            if not stack:
                break
            title = body.replace(r"\\", " ").replace("&", " ")
            stack[-1][2].append((opening, token.end(), title))
    if stack or not body:
        return ""
    body = re.sub(r"\\(?:cline|cmidrule)(?:\([^)]*\))?\{[\d-]+\}", "", body)
    body = re.sub(
        r"\\makecell(?:\[[^\]]*\])?\{(.*?)\}",
        lambda m: re.sub(r"\s+", " ", m.group(1).replace("\\\\", " ")),
        body,
        flags=re.S,
    )
    body = body.replace("\\toprule", "").replace("\\midrule", "").replace("\\bottomrule", "")
    body = body.replace("\\hline", "")
    body = re.sub(r"\\(?:centering|small|footnotesize|ul\b)", "", body)
    body = re.sub(r"\\Xhline\{[^{}]*\}|\\rowcolor(?:\[[^\]]*\])?\{[^{}]*\}", "", body)
    rows = []
    for raw in re.split(r"\\\\", body):
        raw = raw.strip()
        if not raw or raw == "---":
            continue
        raw = re.sub(
            r"\\makecell(?:\[[^\]]*\])?\{(.*?)\}",
            lambda m: re.sub(r"\s+", " ", m.group(1).replace("\\\\", " ")),
            raw,
            flags=re.S,
        )
        cells = []
        for cell in split_cells(raw):
            span = 1
            match = re.match(r"\s*\\multicolumn\s*\{(\d{1,2})\}", cell)
            if match and 1 <= int(match[1]) <= 99:
                span = int(match[1])
                _, pos = take_group(cell, match.end())
                value, end = take_group(cell, pos)
                cell = value + cell[end:]
            cell = replace_cmd(cell, "multirow", 3, lambda opt, args: args[2])
            cell = replace_cmd(cell, "backslashbox", 2, lambda opt, args: " / ".join(args))
            value = convert_inline(cell.replace("\n", " "), macros).replace("|", "/")
            # Pipe table cells are plain text. Inline tags would be printed literally.
            value = re.sub(r"</?(?:b|i)>", "", value)
            cells.append(value)
            # TyPiSet supports horizontal spans on data rows only.
            cells.extend([">" if rows and value else ""] * (span - 1))
        if any(cells):
            rows.append(cells)
    if len(rows) < 2:
        return ""
    # LaTeX defaults to 6pt on each side of a cell. Expose a local
    # reduction to half that amount or less to the stylesheet.
    sep = re.findall(r"\\setlength\s*(?:\{\s*\\tabcolsep\s*\}|\\tabcolsep)"
                     r"\s*\{\s*(\d*\.?\d+)\s*pt\s*\}", block[:opening])
    compact = " {.compact}" if sep and float(sep[-1]) <= 3 else ""
    head = "@table" + (f" #{lab}" if lab else "") + compact + " " + cap
    width = max(map(len, rows))
    original_width = width
    # Blank spacer columns in wide tabulars can force an unnecessary split.
    # A span continuation is not an independent value. Keep its owner.
    if width > 16:
        keep = [i for i in range(width) if i == 0 or any(
            i < len(row) and row[i] not in ("", ">") for row in rows)]
        if len(keep) >= 2:
            rows = [[row[i] if i < len(row) else "" for i in keep] for row in rows]
            width = len(keep)
    # Split oversized tables into panels, repeating the row heading.
    if width < 2:
        return ""
    # Only a resizebox enclosing the outer tabular controls the whole grid.
    resize = re.search(r"\\resizebox\*?\s*\{\s*(\d*\.?\d+)?\s*\\(linewidth|columnwidth|textwidth)\s*\}"
                       r"\s*\{\s*!\s*\}\s*\{\s*$", block[:opening])
    target = None
    if resize and resize[2] in ("linewidth", "textwidth" if wide else "columnwidth"):
        percent = round(float(resize[1] or 1) * 100)
        if 1 <= percent <= 100:
            target = percent
    panel_count = (width - 1 + 14) // 15
    step = (width - 1 + panel_count - 1) // panel_count
    panels = []
    for start in range(1, width, step):
        lines = [head if start == 1 else "@table" + compact + " " + cap + " (continued)"]
        # A compacted result matrix has many short numeric tracks and a
        # longer method label. Give that label two shares of flexible space.
        if target is not None and panel_count == 1:
            lines.extend(["  fit: natural", f"  width: {target}%"])
        elif original_width > width and panel_count == 1:
            numeric = [row for row in rows if row[0] and
                       sum(bool(re.fullmatch(r"[+-]?\d+(?:\.\d+)?%?", cell))
                           for cell in row[1:]) > (width - 1) / 2]
            if numeric and any(len(row[0]) > 2 * max(map(len, row[1:])) for row in numeric):
                lines.append("  widths: 2*" + ",auto" * (width - 1))
        for row in rows:
            padded = row + [""] * (width - len(row))
            cells = padded[:1] + padded[start:start + step]
            if start > 1 and cells[1] == ">" and padded[1] != ">":
                cells[1] = next(c for c in reversed(padded[:start]) if c != ">")
            lines.append("  | " + " | ".join(cells) + " |")
        panels.append("\n".join(lines))
    return "\n\n".join(panels) + "\n"


def relative_grid(block: str, images: list[Image.Image]):
    """Lay out bare includegraphics rows relative to the enclosing line."""
    if len(images) < 2 or re.search(r"\\(?:subfloat|begin\{(?:subfigure|minipage)\})", block):
        return None
    pattern = re.compile(r"\\includegraphics\s*\[\s*width\s*=\s*(\d*\.?\d*)\s*"
                         r"\\linewidth\s*\]\s*\{")
    rows = []
    for part in re.split(r"\\\\|\\par\b|\n\s*\n", block):
        widths = [float(w or 1) for w in pattern.findall(part) if w != "."]
        if widths:
            if min(widths) <= 0 or sum(widths) > 1.00001:
                return None
            rows.append(widths)
    if sum(map(len, rows)) != len(images):
        return None
    layout = []
    source = iter(images)
    y = 0
    for row in rows:
        gap = min(.025, (1 - sum(row)) / max(1, len(row) - 1))
        x = (1 - sum(row) - gap * (len(row) - 1)) / 2
        height = 0
        for w in row:
            image = next(source)
            h = w * image.height / image.width
            layout.append((image, x, y, w, h))
            height = max(height, h)
            x += w + gap
        y += height + .03
    height = y - .03
    scale = min(1600, (4_000_000 / height) ** .5)
    if min(scale, scale * height) < 1:
        return None
    canvas = Image.new("RGB", (round(scale), round(height * scale)), "white")
    for image, x, y, w, h in layout:
        size = max(1, round(w * scale)), max(1, round(h * scale))
        canvas.paste(image.resize(size, Image.Resampling.LANCZOS), (round(x * scale), round(y * scale)))
    return canvas, "100%"


def fixed_grid(block: str, images: list[Image.Image]):
    """Keep physical widths in rows of subfloats separated by paragraph breaks."""
    if not re.search(r"\\subfloat\s*\{", block):
        return None
    pattern = re.compile(r"\\includegraphics\[\s*width\s*=\s*(\d+(?:\.\d+)?)"
                         r"(mm|cm|in|bp|pt)\s*\]")
    units = {"mm": 72 / 25.4, "cm": 72 / 2.54, "in": 72, "bp": 1, "pt": 72 / 72.27}
    rows = []
    for part in re.split(r"\n\s*\n", block):
        widths = [float(value) * units[unit] for value, unit in pattern.findall(part)]
        if widths:
            rows.append(widths)
    if len(rows) < 2 or sum(map(len, rows)) != len(images):
        return None
    # Leave interword space between panels and a baseline between rows.
    gap = 5
    width = max(sum(row) + gap * (len(row) - 1) for row in rows)
    if not 1 <= width <= 9999:
        return None
    layout = []
    y = 0
    source = iter(images)
    for row in rows:
        x = (width - sum(row) - gap * (len(row) - 1)) / 2
        height = 0
        for w in row:
            image = next(source)
            h = w * image.height / image.width
            height = max(height, h)
            layout.append((image, x, y, w, h))
            x += w + gap
        y += height + 11
    height = y - 11
    if not 1 <= height <= 9999:
        return None
    scale = min(3, (4_000_000 / (width * height)) ** .5)
    canvas = Image.new("RGB", (round(width * scale), round(height * scale)), "white")
    for image, x, y, w, h in layout:
        size = max(1, round(w * scale)), max(1, round(h * scale))
        canvas.paste(image.resize(size, Image.Resampling.LANCZOS), (round(x * scale), round(y * scale)))
    return canvas, f"{width:.2f}bp"


def placement_prefix(block: str) -> str:
    placement = re.match(r"\\begin\{(?:figure|table)\}\s*\[\s*!?([bt])!?\s*\]", block)
    if not placement:
        return ""
    return "bottom-" if placement[1] == "b" else "top-"


def raster_width(block: str, path: Path | None, *, wide: bool = False,
                 column_fraction: float | None = None) -> str:
    """Use the source pixel density before downsampling for the book budget."""
    graphic = re.search(r"\\includegraphics\s*(?:\[([^]]*)\])?\s*\{", block)
    if not graphic:
        return "100%"
    options = (graphic[1] or "").strip()
    options = ",".join(opt.strip() for opt in options.split(",") if opt.strip() != "keepaspectratio")
    relative = re.fullmatch(r"width\s*=\s*(\d*\.?\d+)?\s*\\(columnwidth|textwidth|linewidth)", options)
    if relative:
        factor = float(relative[1] or 1)
        if wide and relative[2] == "columnwidth":
            factor *= column_fraction or 1
        elif not wide and relative[2] == "textwidth":
            if column_fraction is None:
                return "100%"
            factor /= column_fraction
        if 0.01 <= factor <= 1:
            return f"{round(factor * 100)}%"
    if not path or path.suffix.lower() not in (".png", ".jpg", ".jpeg"):
        return "100%"
    scale = re.fullmatch(r"scale\s*=\s*(\d*\.?\d+)", options)
    if options and not scale:
        return "100%"
    with Image.open(path) as source:
        dpi = source.info.get("dpi")
        if dpi and dpi[0] > 0:
            width = 72 * source.width / dpi[0] * (float(scale[1]) if scale else 1)
            if 1 <= width <= 2000:
                return f"{width:.2f}bp"
    return "100%"


def convert_figure(block: str, macros: dict[str, str], figs: Figures, wide: bool, index: int) -> str:
    cap = ""
    for m in re.finditer(r"\\caption\{", block):
        cap, _ = take_group(block, m.end() - 1)
    cap = convert_inline(cap.replace("\n", " "), macros)
    lab = ""
    labels = re.findall(r"\\label\{([^}]+)\}", block)
    # Prefer the figure-level label, which is usually the last one.
    if labels:
        lab = sanitize_id(labels[-1])
    if not lab:
        lab = f"fig-{index}"
    graphics = extract_graphics(block)
    if not graphics:
        return ""
    images = []
    captions = []
    for spec, sub in graphics:
        images.append(figs.raster(spec))
        captions.append(convert_inline(sub, macros) if sub else "")
    prefix = "wide-" if wide and not lab.startswith("wide-") else ""
    # An h-only placement requests source order even in a top-float style.
    if re.match(r"\\begin\{figure\}\s*\[\s*!?h!?\s*\]", block) and not wide:
        prefix = "here-"
    if not prefix and not wide and placement_prefix(block) == "bottom-":
        prefix = "bottom-"
    fid = prefix + lab
    if 2 <= len(images) <= 12 and all(captions):
        # Panel group headings cannot host footnotes. Place their markers below the float.
        markers = re.findall(r"\[\^fn\d+\]", cap)
        cap = re.sub(r"\[\^fn\d+\]", "", cap)
        after = "\n" + " ".join(markers) + "\n" if markers else ""
        spans = list(SUBFIGURE_RE.finditer(block))
        panels = [match[1] for match in spans]
        # Equal fractional subfigure widths describe a regular grid. Leave
        # mixed widths and explicit row breaks to the automatic layout.
        widths = [re.match(r"\s*(?:\[[^]]*\]\s*)?\{\s*(0?\.\d+)\s*\\(?:textwidth|linewidth|columnwidth)\s*\}", panel)
                  for panel in panels]
        options = panel_size = ""
        if len(widths) == len(images) and all(widths) and not re.search(
                r"\\end\{subfigure\}\s*(?:\\\\|\\(?:par|newline)\b)", block):
            fractions = {float(width[1]) for width in widths}
            if len(fractions) == 1 and (fraction := fractions.pop()) > 0:
                columns = next(n for n in range(min(4, len(images)), 0, -1) if n * fraction <= 1)
                # A blank line between subfigures starts a new TeX paragraph.
                # Regular explicit rows may leave more space than the grid
                # inferred solely from the maximum number of panels that fit.
                rows = [1]
                for left, right in zip(spans, spans[1:]):
                    if re.search(r"\n[ \t]*\n", block[left.end():right.start()]):
                        rows.append(0)
                    rows[-1] += 1
                if len(rows) > 1 and len(set(rows)) == 1 and rows[0] < columns:
                    columns = rows[0]
                    panel_size = f" | width={max(1, round(100 * fraction * columns))}%"
                options = f"[columns={columns}] "
        lines = [f"@panels #{fid} {options}{cap}"]
        used = {fid}
        for i, (im, sub) in enumerate(zip(images, captions)):
            name = f"{fid}-{i+1}.png"
            path = figs.save(im, name)
            label = re.search(r"\\label\{([^}]+)\}", panels[i]) if len(panels) == len(images) else None
            pid = sanitize_id(label[1]) if label else fid
            if pid in used:
                pid = f"{lab}-{chr(97+i)}"
                while pid in used:
                    pid += "-panel"
            used.add(pid)
            lines.append(f"  {path} | #{pid} {sub}{panel_size}")
        return "\n".join(lines) + "\n" + after
    width = "100%"
    fixed = (fixed_grid(block, images) or relative_grid(block, images)) if len(images) > 1 else None
    if fixed:
        grid, width = fixed
        path = figs.save(grid, f"{fid}.png")
    elif len(images) == 1:
        width = raster_width(block, figs.resolve(graphics[0][0]), wide=wide,
                             column_fraction=figs.column_fraction)
        image = images[0]
        # Negative space immediately before a caption can compensate for
        # whitespace in exported plots. Only remove a substantial pure white
        # border, keeping a pixel of clearance and all nonwhite ink.
        skip = re.search(r"\\includegraphics\s*(?:\[[^]]*\])?\s*\{[^{}]*\}\s*"
                         r"\\vspace\*?\{\s*-\s*(\d*\.?\d+)\s*(?:pt|bp|mm|cm|in)\s*\}\s*"
                         r"\\caption\b", block)
        if skip and float(skip[1]) > 0 and image.mode == "RGB":
            ink = ImageChops.difference(image, Image.new("RGB", image.size, "white")).getbbox()
            if ink and 20 * (image.height - ink[3]) >= image.width:
                image = image.crop((0, 0, image.width, ink[3] + 1))
        path = figs.save(image, f"{fid}.png")
    else:
        cols = 2 if len(images) <= 4 else 3
        if len(images) >= 7:
            cols = 4
        path = figs.save(compose_grid(images, cols), f"{fid}.png")
        figs.notes.append(f"{fid}: composed {len(images)} source images into one figure")
    return f"@figure #{fid} {cap}\n  {path} | width={width} | caption=bottom\n"


def convert_list(block: str, macros: dict[str, str], ordered: bool, *,
                 mark_continuations: bool = True) -> str:
    items = re.split(r"\\item\b", block)
    lines = []
    custom = ordered and item_ordinal(items[0], 1).startswith("(")
    for n, item in enumerate(items[1:], 1):
        item = re.sub(r"\\end\{(?:itemize|enumerate)\}", "", item)
        item = convert_body(item, macros, None, nested=True, list_item=mark_continuations)
        # Keep display blocks separate so labels and matrix rows survive.
        item = item.strip()
        if not item:
            continue
        mark = f"{n}." if ordered else "-"
        if custom:
            mark = item_ordinal(items[0], n)
        lines.append(f"{mark} {item}")
    # Literal markers need paragraph boundaries to remain on separate lines.
    separator = "\n\n" if custom else "\n"
    return separator.join(lines) + "\n"


def resolve_wide_refs(text: str, *, numbered_sections: bool = False) -> str:
    # Placement prefixes belong to the converted ID, not the source label.
    ids = set(re.findall(r"^@(?:figure|table|panels) #([\w.-]+)", text, re.M))

    def resolve(match):
        key = match[1]
        if key not in ids:
            for prefix in ("wide-", "here-", "bottom-", "top-"):
                if prefix + key in ids:
                    return "[#" + prefix + key + "]"
        return match[0]

    text = re.sub(r"\[#([\w.-]+)\]", resolve, text)
    # Native float links already include the object name. Only remove a
    # matching source noun when the destination is a known float or panel.
    names = {}
    for kind, anchor in re.findall(r"^@(figure|table|panels) #([\w.-]+)", text, re.M):
        names[anchor] = "Table" if kind == "table" else "Figure"
    for anchor in re.findall(r"^@algorithm #([\w.-]+)", text, re.M):
        names[anchor] = "Algorithm"
    for group in re.finditer(r"^@panels [^\n]*(?:\n  [^\n]+)+", text, re.M):
        for panel in re.findall(r"\| #([\w.-]+)", group[0]):
            names[panel] = "Figure"

    def link(match):
        noun = "Figure" if match[1] == "Fig." else match[1]
        return match[2] if names.get(match[3]) == noun else match[0]

    # Keep the plural noun once by using native grouped references. Check
    # both destinations, since a conjunction can also join unrelated objects.
    targets = {anchor: kind for kind, anchor in
               re.findall(r"^@(\w+) #([\w.-]+)", text, re.M)}

    def pair(match):
        noun, first, second = match.groups()
        kind = targets.get(first)
        if not kind or kind != targets.get(second) or first == second:
            return match[0]
        plural = kind[:-1] + "ies" if kind.endswith("y") else kind + "s"
        if kind not in ACADEMIC_TITLES.values() or noun.lower() != plural:
            return match[0]
        return ("[##" if noun[0].isupper() else "[#") + first + ", #" + second + "]"

    text = re.sub(r"\b([A-Za-z]+s)[ \t~]+\[#([\w.-]+)\][ \t~]+and[ \t~]+\[#([\w.-]+)\]",
                  pair, text)

    if numbered_sections:
        sections = set(re.findall(r"^#{2,3} .+? \{#([\w.-]+)\}", text, re.M))
        text = re.sub(r"(?:\b(?i:Section|Appendix)[ \t~]+)?\[#([\w.-]+)\]",
                      lambda m: "[§" + m[1] + "]" if m[1] in sections else m[0], text)

    return re.sub(r"\b(Figure|Fig\.|Table|Algorithm)[ \t~]+(\[#([\w.-]+)\])", link, text)


def extract_footnotes(text: str, macros: dict[str, str], *, prefix: str = "fn") -> tuple[str, list[tuple[str, str]]]:
    """Number notes once, before a document is split into environments."""
    notes = []
    pending = []
    out = []
    pos = 0
    for match in re.finditer(r"\\footnote(mark|text)?\b(?!\s*\[)", text):
        if match.start() < pos:
            continue
        kind = match[1]
        if kind == "mark":
            out.append(text[pos:match.start()])
            out.append(f"[^{prefix}{len(notes)+1}]")
            pos = match.end()
            pending.append(len(notes))
            notes.append(None)
            continue
        if not re.compile(r"\s*\{").match(text, match.end()):
            continue
        body, end = take_group(text, match.end())
        out.append(text[pos:match.start()])
        if kind == "text" and pending:
            index = pending.pop()
        else:
            index = len(notes)
            notes.append(None)
            out.append(f"[^{prefix}{index+1}]")
        notes[index] = (f"{prefix}{index+1}", convert_inline(body, macros))
        pos = end
    out.append(text[pos:])
    result = "".join(out)
    for index in pending:
        result = result.replace(f"[^{prefix}{index+1}]", r"\footnotemark")
    return result, [note for note in notes if note is not None]


def math_columns(text: str) -> str:
    """Balance a formula-only enumeration down columns in one unnumbered display."""
    labels = {}

    def columns(match):
        count = int(match[1])
        items = re.split(r"\\item\b", match[3])
        alpha = match[2] is not None
        if items[0].strip() or len(items) <= count or (alpha and len(items) > 27):
            return match[0]
        cells, refs = [], {}
        for n, raw in enumerate(items[1:], 1):
            item = re.fullmatch(r"\s*(?:\\label\{([^{}]+)\}\s*)?\$([^$&]+)\$([.,;:]?)\s*", raw)
            if not item:
                return match[0]
            number = chr(96 + n) if alpha else str(n)
            marker = "(" + number + ")" if alpha else number + "."
            if item[1]:
                refs[item[1]] = marker if alpha else number
            cells.append(r"\mathrm{" + marker + r"}\quad " + item[2].strip() + item[3])
        labels.update(refs)
        rows = (len(cells) + count - 1) // count
        cells.extend([""] * (rows * count - len(cells)))
        matrix = r" \\ ".join(" & ".join(cells[i::rows]) for i in range(rows))
        return "\n\n" + r"\[\begin{matrix}" + matrix + r"\end{matrix}\]" + "\n\n"

    text = re.sub(r"\\begin\{multicols\}\{([2-9])\}\s*\\begin\{enumerate\}"
                  r"(?:\[((?:\\upshape\s*)?\(a\))\])?(.*?)\\end\{enumerate\}\s*\\end\{multicols\}",
                  columns, text, flags=re.S)
    return re.sub(r"\\ref\{([^{}]+)\}", lambda m: labels.get(m[1], m[0]), text)


def extract_references(text: str) -> tuple[str, list[str]]:
    """Keep formatted LaTeX bibliographies as native, keyed reference lines."""
    refs = []

    def bibliography(match):
        items = re.split(r"\\bibitem\s*(?:\[[^\]]*\]\s*)?\{([^{}]+)\}", match[1])
        if len(items) < 3:
            return match[0]
        for key, entry in zip(items[1::2], items[2::2]):
            entry = re.sub(r"\\BibitemShut\b.*", "", entry, flags=re.S)
            entry = entry.replace(r"\href@noop", "")
            # Editors may be nested inside another bibinfo field.
            for name in ("bibfield", "bibinfo", "bibinfo", "href", "Eprint"):
                entry = replace_cmd(entry, name, 2, lambda opt, args: args[1])
            entry = re.sub(r"\\(?:newblock|BibitemOpen|em|bf)\b", " ", entry)
            entry = re.sub(r"\\(?:bibfnamefont|bibnamefont|citenamefont|natexlab)\b", "", entry)
            entry = convert_inline(re.sub(r"\s+", " ", entry), {})
            refs.append(f"@ref {key} {entry}")
        return "\n\n"

    body = re.sub(r"\\begin\{thebibliography\}(.*?)\\end\{thebibliography\}", bibliography, text, flags=re.S)
    return body, refs


def algorithm_fields(source: str) -> dict[str, str]:
    """Read algorithm2e field commands, including declarations before the body."""
    return {key: name.lower() for key, name in re.findall(
        r"\\SetKw(?:InOut|Input)\s*\{(\w+)\}\s*\{(\w+)\}", strip_comments(source))}


def braced_algorithm(block: str, macros: dict[str, str], preamble: str = "") -> str:
    """Convert line-oriented algorithm2e input/output and braced loops."""
    header = re.search(r"\\caption\s*\{", block)
    if not header:
        return ""
    title, pos = take_group(block, header.end() - 1)
    label = re.search(r"\\label\{([^{}]+)\}", block)
    anchor = " #" + sanitize_id(label[1]) if label else ""
    lines = [f"@algorithm{anchor} {convert_inline(' '.join(title.split()), macros)}",
             "  comments: inline"]
    fields = {**algorithm_fields(preamble), **algorithm_fields(block)}
    comments = set(re.findall(r"\\SetCommentSty\s*\{(\w+)\}", strip_comments(preamble + "\n" + block)))
    options = {option.strip() for group in re.findall(
        r"\\usepackage\s*\[([^]]+)\]\s*\{algorithm2e\}", strip_comments(preamble))
        for option in group.split(",")}
    implicit_end = bool(options & {"vlined", "noend"})
    stack = []
    for raw in block[pos:].splitlines():
        raw = raw.strip().rstrip("\\").strip()
        if not raw or raw.startswith((r"\label", r"\end{algorithm", r"\SetKwInOut",
                                      r"\SetKwInput", r"\SetCommentSty")):
            continue
        if raw == "}" and stack:
            raw = "end" + stack.pop()
            if implicit_end:
                continue
        call = re.match(r"\\(\w+)(?:\[[^]]*\])?\s*\{", raw)
        keyword = ""
        if call:
            name = call[1]
            arg, end = take_group(raw, call.end() - 1)
            if name in fields:
                keyword = {"input": "in:", "output": "out:"}.get(fields[name], fields[name] + ":")
                raw = arg
            elif name in ("For", "While", "If", "ForEach") and raw[end:].strip() == "{":
                keyword, raw = name.lower(), arg
            elif name in comments or name in ("tcp", "tcc") or name.lower().endswith("comment"):
                keyword, raw = "//", arg
            elif name == "text":
                raw = arg + raw[end:]
        text = convert_inline(raw, macros)
        if text:
            lines.append("  " * (1 + len(stack)) + (keyword + " " + text).strip())
        if keyword in ("for", "while", "if", "foreach"):
            stack.append(keyword)
    return "\n".join(lines) + "\n" if not stack and len(lines) > 2 else ""


def convert_algorithmic(block: str, macros: dict[str, str], *, preamble: str = "") -> str:
    """Lower a line-oriented algorithmic float to the algorithms package."""
    body = re.search(r"\\begin\{algorithmic\}(?:\[\d+\])?(.*?)\\end\{algorithmic\}",
                     block, re.S)
    if not body:
        if algorithm_fields(block) or algorithm_fields(preamble):
            converted = braced_algorithm(block, macros, preamble)
            if converted:
                return converted
        return convert_prose(block, macros)
    caption = re.search(r"\\caption\s*(?:\[[^]]*\])?\s*\{", block)
    title = take_group(block, caption.end() - 1)[0] if caption else "Algorithm"
    label = re.search(r"\\label\{([^{}]+)\}", block)
    anchor = " #" + sanitize_id(label[1]) if label else ""
    lines = [f"@algorithm{anchor} {convert_inline(' '.join(title.split()), macros)}"]
    lines.append("  comments: inline")
    opening = {"if", "for", "forall", "while", "repeat", "loop"}
    branches = {"else", "elsif", "elseif"}
    fields = {"require": "in:", "ensure": "out:", "state": "", "statex": ""}
    depth = 0
    for raw in body[1].splitlines():
        if not raw.strip():
            continue
        match = re.match(r"\s*\\([a-zA-Z]+)\b(.*)", raw)
        if not match:
            value = convert_inline(raw.strip(), macros)
            if len(lines) > 2:
                lines[-1] += " " + value
            else:
                lines.append("  " + value)
            continue
        command, value = match[1].lower(), match[2].strip()
        closing = command.startswith("end") or command == "until"
        if closing or command in branches:
            depth = max(depth - 1, 0)
        value = replace_cmd(value, "Comment", 1, lambda opt, args: " // " + args[0])
        value = re.sub(r"\\Return\b", "return", value)
        text = convert_inline(value, macros).replace("<b>", "").replace("</b>", "")
        keyword = fields.get(command, command)
        step = (keyword + " " + text).strip()
        if step:
            lines.append("  " * (depth + 1) + step)
        if command in opening or command in branches:
            depth += 1
    if len(lines) == 2:
        return convert_prose(block, macros)
    return "\n".join(lines) + "\n"


ACADEMIC_TITLES = {name.title(): name for name in (
    "theorem", "definition", "lemma", "example", "proposition", "corollary",
    "assumption", "remark", "question")}
ACADEMIC_TITLES["Open Problem"] = "openproblem"


def _academic_counters(preamble: str, independent_only: bool = False):
    """Resolve independent, section-scoped and shared LaTeX statement counters."""
    pattern = re.compile(
        r"\\new(?:theorem|definition)\s*\{(\w+)\}\s*(?:\[(\w+)\]\s*)?\{\s*"
        r"(?:(?:\\hspace\*?\{[^{}]*\}|\\(?:bf|it|bfseries|itshape)\b)\s*)*"
        r"([A-Za-z ]+)\s*\}(?:\s*\[([^]]+)\])?")
    commands = {}
    settings = {}
    for env, shared, title, parent in pattern.findall(strip_comments(preamble)):
        command = ACADEMIC_TITLES.get(title.strip().title())
        if not command or parent not in ("", "section"):
            continue
        if independent_only and (parent or shared):
            continue
        if shared:
            if shared not in commands or parent:
                continue
            counter = settings[commands[shared]]
        else:
            counter = (parent or "document", command)
        if command in settings and settings[command] != counter:
            continue
        commands[env] = command
        settings[command] = counter
    return commands, settings


def academic_environments(preamble: str) -> dict[str, str]:
    """Independent document counters for callers using academic_settings."""
    return _academic_counters(preamble, independent_only=True)[0]


def academic_declarations(preamble: str) -> tuple[dict[str, str], str]:
    """Return the environment map for convert_body and matching @set lines."""
    commands, settings = _academic_counters(preamble)
    return commands, "\n".join(f"@set {name} scope={scope} counter={counter}"
                              for name, (scope, counter) in sorted(settings.items()))


def academic_settings(environments: dict[str, str]) -> str:
    return "\n".join(f"@set {kind} scope=document counter={kind}"
                     for kind in sorted(set(environments.values())))


def academic_block(kind, chunk, command, macros, figs):
    inner = chunk.removeprefix(r"\begin{" + kind + "}").removesuffix(r"\end{" + kind + "}")
    title, offset = take_optional(inner, 0)
    inner = inner[offset:].strip()
    label = re.match(r"\\label\{([^{}]+)\}", inner)
    head = "@" + command
    if label:
        head += " #" + sanitize_id(label[1])
        inner = inner[label.end():]
    if title:
        head += (" !" if command == "proof" else " ") + convert_inline(title, macros)
    if command == "proof":
        # The academic package supplies the closing mark on the last row.
        inner = re.sub(r"\\qedhere\b(?=\s*\\end\{multline\*\}\s*$)", "", inner)
    body = convert_body(inner, macros, figs, nested=True).strip()
    # Package prose is plain text. Drop inline formatting tags only after
    # conversion so that legacy font switches in formulas stay intact.
    body = re.sub(r"</?[ib]>", "", body)
    return head + "\n" + "\n".join("  " + line if line else "" for line in body.splitlines()) + "\n"


def convert_body(text: str, macros: dict[str, str], figs: Figures | None, nested: bool = False,
                 *, environments: dict[str, str] | None = None, preamble: str = "",
                 list_item: bool = False) -> str:
    text = expand_macros(text, macros)
    text = choose_if(text, "false", False)
    # A centered title between column switches starts a separate part.
    # Only consume layout commands around it, never arbitrary intervening prose.
    text = re.sub(
        r"\\onecolumngrid\s*\\begin\{center\}\s*\{\\large\s*\\bf\s+([^{}]+)\}\s*"
        r"\\end\{center\}\s*(?:\\setcounter\{page\}\{\d+\}\s*)?"
        r"(?:\\vspace\*?\{[^{}]*\}\s*)?\\twocolumngrid",
        lambda m: r"\appendix\section{" + m[1] + "}", text)
    notes, references = [], []
    if not nested:
        text, references = extract_references(text)
        text = resolve_item_refs(math_columns(text))
        text, notes = extract_footnotes(text, macros)

    academic = {**environments, "proof": "proof"} if environments else {}
    if academic:
        for title, command in ACADEMIC_TITLES.items():
            if command not in environments.values():
                continue
            text = re.sub(r"\b" + re.escape(title) + r"[~ ]+(?=\\ref\{)", "", text)
    extra = "".join("|" + re.escape(name) for name in academic)
    parts: list[tuple[str, str]] = []
    pos = 0
    env = re.compile(
        r"\\begin\{(algorithm\*?|figure\*?|table\*?|itemize|enumerate|equation\*?|eqnarray\*?|align\*?|gather\*?|multline\*|verbatim|lstlisting|tcolorbox|quote|displaymath" + extra + r")\}"
    )
    fig_i = 0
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

    # An inline float does not end a TeX paragraph. Emit the float after
    # that paragraph so it cannot interrupt line breaking or add an indent.
    for i in range(1, len(parts) - 1):
        if parts[i][0] not in ("figure", "figure*", "table", "table*"):
            continue
        before, after = parts[i - 1], parts[i + 1]
        if before[0] != "text" or after[0] != "text":
            continue
        left, right = before[1], after[1]
        if (not left.strip() or not right.strip() or re.search(r"\n[ \t]*\n\s*$", left)
                or re.match(r"\s*\n[ \t]*\n", right) or not right.lstrip()[0].isalpha()
                or re.search(r"\\(?:par|(?:sub)*section\*?\{[^{}]*\})\s*$", left)):
            continue
        tail = re.split(r"(\n[ \t]*\n|\\(?:par|(?:sub)*section)\b)", right, maxsplit=1)
        parts[i - 1] = ("text", left.rstrip() + " " + tail[0].lstrip())
        parts[i + 1] = ("text", "".join(tail[1:]))

    out: list[str] = []
    in_appendix = False
    for kind, chunk in parts:
        if kind == "text":
            out.append(convert_prose(chunk, macros, in_appendix, nested=nested,
                                     item_start=not any(out) if list_item else None))
            in_appendix |= bool(re.search(r"\\appendix\b", chunk))
        elif kind in academic:
            out.append(academic_block(kind, chunk, academic[kind], macros, figs))
        elif kind.startswith("algorithm"):
            out.append(convert_algorithmic(chunk, macros, preamble=preamble))
        elif kind.startswith("figure") and figs is not None:
            fig_i += 1
            out.append(convert_figure(chunk, macros, figs, kind.endswith("*"), fig_i))
        elif kind.startswith("table"):
            out.append(convert_table(chunk, macros, kind.endswith("*")))
        elif kind in ("itemize", "enumerate"):
            inner = chunk.removeprefix(r"\begin{" + kind + "}")
            # Academic package bodies accept plain text, not XML paragraphs.
            out.append(convert_list(inner, macros, kind == "enumerate",
                                    mark_continuations=not nested))
        elif kind.startswith(("equation", "eqnarray")) or kind in ("align", "align*", "gather", "gather*", "multline*", "displaymath"):
            body = chunk.removeprefix(r"\begin{" + kind + "}").removesuffix(r"\end{" + kind + "}")
            aligned = re.fullmatch(
                r"\s*(\\label\{[^{}]+\})?\s*\\begin\{aligned\}(.*?)\\end\{aligned\}\s*"
                r"(\\label\{[^{}]+\})?\s*", body, re.S)
            if aligned and kind in ("equation", "equation*", "displaymath"):
                out.append(convert_align(aligned[2], kind != "equation", single_number=True,
                                         label=aligned[1] or aligned[3] or ""))
            elif kind == "multline*":
                # Preserve explicit row breaks, including nested matrices.
                out.append(convert_align(body, True, gather=True))
            elif kind.startswith("eqnarray"):
                out.append(convert_align(body, kind.endswith("*"), eqnarray=True))
            elif kind.startswith(("align", "gather")):
                out.append(convert_align(body, kind.endswith("*"), kind.startswith("gather")))
            else:
                out.append("$$\n" + convert_math(body) + "\n$$\n")
        elif kind in ("verbatim", "lstlisting"):
            body = re.sub(r"\\begin\{[^}]+\}|\\end\{[^}]+\}", "", chunk).strip("\n")
            out.append(":::code Listing\n" + body + "\n:::\n")
        elif kind == "tcolorbox":
            title = ""
            tm = re.search(r"title=([^,\]]+)", chunk)
            if tm:
                title = convert_inline(tm.group(1), macros)
            listing = ""
            lm = re.search(r"\\lstinputlisting\{([^}]+)\}", chunk)
            if lm and figs is not None:
                src = figs.src / lm.group(1)
                if src.exists():
                    listing = read(src)
            if listing:
                out.append(f":::code {title or 'Prompt'}\n{listing.rstrip()}\n:::\n")
            else:
                out.append(convert_prose(chunk, macros))
        else:
            out.append(convert_prose(chunk, macros))
    result = "\n".join(p for p in out if p and p.strip())
    if notes and not nested:
        result += "\n\n" + "\n".join(f"[^{nid}]: {body}" for nid, body in notes) + "\n"
    if references:
        result += "\n\n" + "\n".join(references) + "\n"
    return result if nested else resolve_wide_refs(result)


def convert_prose(text: str, macros: dict[str, str], in_appendix: bool = False,
                  *, item_start: bool | None = None, nested: bool = False) -> str:
    text = expand_macros(text, macros)
    text = re.sub(r"\\(?:clearpage|makeatletter|makeatother)\b", "", text)
    # Grouped displays retain their row labels and native sequential numbers.
    text = re.sub(r"\\(?:begin|end)\{subequations\}", "", text)
    text = re.sub(r"\\setcounter\{(?:equation|figure|table|page)\}\{\d+\}", "", text)
    text = re.sub(r"\\renewcommand\{\\bibnumfmt\}\[1\]\{[^{}]*\}", "", text)
    # Counter formatting is supplied by the target style, not printed prose.
    text = re.sub(r"\\renewcommand\s*\{\\the(?:figure|table|equation)\}\s*\{(?:[^{}]|\{[^{}]*\})*\}",
                  "", text)
    # Acknowledgment environments supply their own unnumbered heading.
    ack = r"ack|acks|acknowledgments|acknowledgements"
    text = re.sub(r"\\begin\{(?:" + ack + r")\}",
                  lambda _: "\n\n" + macros.get("acksection", r"\section*{Acknowledgments}")
                  + r"\label{acknowledgments}" + "\n\n", text)
    text = re.sub(r"\\end\{(?:" + ack + r")\}", "\n\n", text)
    # Preserve the appendix boundary without manufacturing a numbered heading.
    appendix = re.search(r"\\appendix\b", text)
    text = re.sub(r"\\appendix\b", "", text)
    def heading(match: re.Match) -> str:
        level = {"section": "##", "subsection": "###", "subsubsection": "####", "paragraph": "####"}[match.group(1)]
        title = convert_inline(match.group(3), macros)
        anchor = " {#" + sanitize_id(match[4]) + "}" if match[4] else ""
        if (in_appendix or (appendix and match.start() >= appendix.start())) and level == "##" and not match[2]:
            anchor = " {.appendix}" + anchor
        return f"\n\n{level} {title}{anchor}\n\n"

    text = re.sub(
        r"\\(section|subsection|subsubsection|paragraph)(\*)?(?:\[[^\]]*\])?\{([^{}]*(?:\{[^{}]*\}[^{}]*)*)\}"
        r"(?:\s*\\label\s*\{([^{}]+)\})?",
        heading,
        text,
    )
    # Separate displays from adjacent prose before inline formatting.
    # Match inline pairs as well so adjacent $x$$_i$ cannot open a display.
    def display(match):
        if match[1] is None and match[2] is None:
            return match[0]
        return "\n\n$$\n" + convert_math(match[1] if match[1] is not None else match[2]) + "\n$$\n\n"

    text = re.sub(r"\\\$|\\\[(.*?)\\\]|\$\$(.*?)\$\$|\$(?:\\.|[^$\\])+\$", display, text, flags=re.S)
    blocks = re.split(r"\n\s*\n", text)
    rendered = []
    for block in blocks:
        block = block.strip()
        if not block:
            continue
        if block.startswith("##"):
            rendered.append(block)
            continue
        if block.startswith("$$"):
            rendered.append(block)
            continue
        para = convert_inline(block.replace("\n", " ").replace(r"\allowbreak", ""), macros)
        if para:
            # Only the first paragraph is on the Markdown marker line. A
            # display can interrupt the item without ending its indentation.
            if item_start is False or (item_start and rendered):
                para = f'<p class="list-continuation">{para}</p>'
            elif not nested and re.fullmatch(r"<(i|b)>.*</\1>", para):
                # A standalone XML element becomes a block in TyPiSet. Keep
                # the paragraph as the block and the font switch inline.
                para = f"<p>{para}</p>"
            rendered.append(para)
    return "\n\n".join(rendered) + ("\n" if rendered else "")


def sanitize_bib(src: Path, dest: Path, extra: Path | None = None) -> None:
    text = ""
    if extra and extra.exists():
        text += read(extra) + "\n"
    text += read(src)
    # Drop oversized abstract/keyword fields that are unused by the presets.
    text = re.sub(r"\n\s*abstract\s*=\s*\{(?:[^{}]|\{[^{}]*\})*\},?", "\n", text, flags=re.I)
    text = re.sub(r"\n\s*keywords\s*=\s*\{(?:[^{}]|\{[^{}]*\})*\},?", "\n", text, flags=re.I)
    dest.write_text(text, encoding="utf-8")


def write_acm() -> None:
    src = ROOT / "2605.15206/src"
    dest = OUT / "acm-agentstop"
    figs = Figures(src, dest / "figures")
    main = read(src / "main.tex")
    body = []
    for name in (
        "intro",
        "background",
        "problem",
        "methodology",
        "experiment_setup",
        "experiment_results",
        "discussion",
        "conclusion",
    ):
        body.append(read(src / f"{name}.tex"))
    body.append("\n## Acknowledgments {#acknowledgments}\n\nHamed Haddadi’s affiliation includes Imperial College London.\n")
    # appendix follows the ACM bibliography in the source; TyPiSet emits references last
    appendix = read(src / "appendix.tex").replace("\\appendix", "")
    prompts = read(src / "prompts.tex")
    macros = {"system": "AgentStop"}
    # \red is a one-arg macro; handle separately
    text = "\n\n".join(body) + "\n\n" + appendix + "\n\n" + prompts
    text = strip_comments(text)
    text = replace_cmd(text, "red", 1, lambda opt, args: args[0])
    text = text.replace("\\appendix", "")
    text = text.replace("\\onecolumn", "")
    text = text.replace("\\balance", "")
    converted = convert_body(text, macros, figs)
    # appendix headings
    converted = converted.replace("## More Implementation and Evaluation Details", "## More Implementation and Evaluation Details {#app-eval}")
    converted = converted.replace("## Artifact Evaluation", "## Artifact Evaluation {#app-artifact}")
    converted = converted.replace("## Agent Prompts", "## Agent Prompts {#app-prompts}")

    abstract = (
        "Autonomous agents powered by large language models (LLMs) are increasingly used to automate complex, multi-step tasks such as coding or web-based question answering. While remote, cloud-based agents offer scalability and ease of deployment, they raise privacy concerns, depend on network connectivity, and incur recurring API costs. Deploying agents locally on user devices mitigates these issues by preserving data privacy and eliminating usage-based fees. However, agentic workflows are far more resource-intensive than typical LLM interactions. Iterative reasoning, tool use, and failure retries substantially increase token consumption, often expending significant compute without successfully completing tasks. "
        "In this work, we investigate the time, token, and energy overhead of locally deployed LLM-based agents on consumer hardware. Our measurements show that agentic execution increases GPU power draw, temperature, and battery drain compared to single-inference workloads. To address this inefficiency, we introduce AgentStop, a lightweight efficiency supervisor that predicts and preemptively terminates trajectories unlikely to succeed. Leveraging low-cost execution signals, such as token-level log probabilities, AgentStop can reduce wasted energy by 15-20% with minimal impact on task performance (<5% utility drop) for challenging web-based question answering and coding benchmarks. These findings position predictive early termination as a practical mechanism for enabling sustainable, privacy-preserving LLM agents on user devices. "
        "Our project code and data are available at https://github.com/brave-experiments/AgentStop."
    )
    md = f"""@import figures
@import algorithms
@import align
@import tables
@import listings
@article
@cite-style author-year

# AgentStop: Terminating Local AI Agents Early to Save Energy in Consumer Devices
@author Dzung Pham
@affiliation University of Massachusetts Amherst, Amherst, Massachusetts, USA
@affiliation dzungpham@cs.umass.edu
@author Kleomenis Katevas
@affiliation Brave Software, London, UK
@affiliation kkatevas@brave.com
@author Ali Shahin Shamsabadi
@affiliation Brave Software, London, UK
@affiliation ashahinshamsabadi@brave.com
@author Hamed Haddadi
@affiliation Brave Software, Imperial College London, London, UK
@affiliation h.haddadi@imperial.ac.uk
@abstract {abstract}
@keywords language models, local agents, energy, efficiency, early stop

<concepts><label>CCS Concepts.</label> Computing methodologies: Artificial intelligence. Hardware: Power and energy.</concepts>

<publication><label>ACM Reference Format.</label> Dzung Pham, Kleomenis Katevas, Ali Shahin Shamsabadi, and Hamed Haddadi. 2026. AgentStop: Terminating Local AI Agents Early to Save Energy in Consumer Devices. In ACM Conference on AI and Agentic Systems (CAIS ’26), May 26–29, 2026, San Jose, CA, USA. ACM, New York, NY, USA, 20 pages. https://doi.org/10.1145/3786335.3813163</publication>

{converted}
"""
    (dest / "paper.md").write_text(md, encoding="utf-8")
    sanitize_bib(src / "references.bib", dest / "references.bib")
    figs.fit_budget()
    (dest / "CONVERT_NOTES.txt").write_text("\n".join(figs.notes) + "\n", encoding="utf-8")
    print("ACM figures", len(list((dest / "figures").glob("*.png"))), "notes", figs.notes)


def write_ieee() -> None:
    src = ROOT / "2101.01036/src"
    dest = OUT / "ieee-vis30k"
    figs = Figures(src, dest / "figures")
    main = read(src / "VisImageData.tex")
    # Keep the document body only.
    body = main.split("\\begin{document}", 1)[1]
    body = body.split("\\end{document}", 1)[0]
    body = flatten_inputs(body, src)
    body = strip_comments(body)
    body = drop_env(body, "comment")
    body = choose_if(body, "CLASSOPTIONcompsoc", True)
    body = choose_if(body, "CLASSINFOpdf", True)
    macros = {
        "dataname": "VIS30K",
        "toolname": "VISImageNavigator",
        "toolnameshort": "VIN",
        "imagesall": "29,689",
        "imagesfig": "26,776",
        "imagestab": "2,913",
        "imagesvis": "13,509",
        "imagesscivis": "3,232",
        "imagesinfovis": "7,834",
        "imagesvast": "5,114",
        "papers": "2,916",
        "eg": "e.g.",
        "ie": "i.e.",
        "changes": "",
        "changesR": "",
    }
    # Unwrap review macros before other conversions.
    for _ in range(4):
        body = replace_cmd(body, "changes", 1, lambda opt, args: args[0])
        body = replace_cmd(body, "changesR", 1, lambda opt, args: args[0])
    # Drop title/author/maketitle chrome; metadata is rewritten below.
    body = re.sub(r"\\title\{.*?\}", "", body, flags=re.S)
    body = re.sub(r"\\author\{.*?\n\}", "", body, flags=re.S)
    body = re.sub(r"\\markboth\{.*?\}\{.*?\}", "", body)
    body = body.replace("\\maketitle", "").replace("\\IEEEpeerreviewmaketitle", "")
    body = re.sub(r"\\begin\{abstract\}.*?\\end\{abstract\}", "", body, flags=re.S)
    body = re.sub(r"\\begin\{IEEEkeywords\}.*?\\end\{IEEEkeywords\}", "", body, flags=re.S)
    body = re.sub(r"\\IEEEtitleabstractindextext\{.*?\}", "", body, flags=re.S)
    body = body.replace("\\bibliographystyle{IEEEtranS}", "")
    body = re.sub(r"\\bibliography\{[^}]+\}", "", body)
    body = body.replace("\\onecolumn", "").replace("\\clearpage", "")
    body = re.sub(r"\\begin\{minipage\}.*?\\end\{minipage\}", "", body, flags=re.S)
    body = body.replace("\\begin{multicols}{2}", "").replace("\\end{multicols}", "")
    body = re.sub(r"\\IEEEcompsocitemizethanks\{.*?\}", "", body, flags=re.S)
    body = body.replace("\\IEEEraisesectionheading", "")
    start = re.search(r"\\(?:IEEEraisesectionheading\{)?\\section", body)
    if start:
        body = body[start.start() :]
    converted = convert_body(body, macros, figs)
    abstract = (
        "We present the VIS30K dataset, a collection of 29,689 images that represents 30 years of figures and tables from each track of the IEEE Visualization conference series (Vis, SciVis, InfoVis, VAST). VIS30K's comprehensive coverage of the scientific literature in visualization not only reflects the progress of the field but also enables researchers to study the evolution of the state-of-the-art and to find relevant work based on graphical content. "
        "We describe the dataset and our semi-automatic collection process, which couples convolutional neural networks (CNN) with curation. Extracting figures and tables semi-automatically allows us to verify that no images are overlooked or extracted erroneously. "
        "To improve quality further, we engaged in a peer-search process for high-quality figures from early IEEE Visualization papers. With the resulting data, we also contribute VISImageNavigator (VIN, visimagenavigator.github.io), a web-based tool that facilitates searching and exploring VIS30K by author names, paper keywords, title and abstract, and years."
    )
    authors = [
        ("Jian Chen", "The Ohio State University, USA", "chen.8028@osu.edu"),
        ("Meng Ling", "The Ohio State University, USA", "ling.253@osu.edu"),
        ("Rui Li", "The Ohio State University, USA", "li.8950@osu.edu"),
        ("Petra Isenberg", "Inria, France", "petra.isenberg@inria.fr"),
        ("Tobias Isenberg", "Inria, France", "tobias.isenberg@inria.fr"),
        ("Michael Sedlmair", "University of Stuttgart, Germany", "michael.sedlmair@visus.uni-stuttgart.de"),
        ("Torsten Möller", "University of Vienna, Austria", "torsten.moeller@univie.ac.at"),
        ("Robert S. Laramee", "University of Nottingham, UK", "robert.laramee@nottingham.ac.uk"),
        ("Han-Wei Shen", "The Ohio State University, USA", "shen.94@osu.edu"),
        ("Katharina Wünsche", "University of Vienna, Austria", "katharina.wuensche@univie.ac.at"),
        ("Qiru Wang", "University of Nottingham, UK", "qiru.wang@nottingham.ac.uk"),
    ]
    bylines = []
    for name, aff, email in authors:
        bylines.append(f"@author {name}\n@affiliation {aff}\n@affiliation {email}")
    md = f"""@import figures
@import algorithms
@import align
@import tables
@article

# VIS30K: A Collection of Figures and Tables from IEEE Visualization Conference Publications
{chr(10).join(bylines)}
@abstract {abstract}
@keywords Visualization, IEEE VIS, InfoVis, SciVis, VAST, dataset, bibliometrics, images, figures, tables

{converted}
"""
    (dest / "paper.md").write_text(md, encoding="utf-8")
    sanitize_bib(
        src / "VisImageData.bib",
        dest / "references.bib",
        Path("/usr/share/texlive/texmf-dist/bibtex/bib/ieeetran/IEEEabrv.bib"),
    )
    figs.fit_budget()
    (dest / "CONVERT_NOTES.txt").write_text("\n".join(figs.notes) + "\n", encoding="utf-8")
    print("IEEE figures", len(list((dest / "figures").glob("*.png"))), "notes", figs.notes)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--paper", choices=("acm", "ieee", "both"), default="both")
    args = parser.parse_args()
    if args.paper in ("acm", "both"):
        write_acm()
    if args.paper in ("ieee", "both"):
        write_ieee()


if __name__ == "__main__":
    main()
