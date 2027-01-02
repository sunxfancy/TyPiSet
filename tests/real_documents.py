"""Offline regression cases drawn from repository documents."""
from pathlib import Path
import re
from layout_quality import report
import subprocess
import sys
import tempfile

try:
    import fitz
except ImportError:
    sys.exit(77)

ROOT = Path(__file__).resolve().parents[1]
ARTICLES = ("IR", "FORMAT", "CASCADE", "PARSER", "PAGING")
PAPERS = ("acm-agentstop", "ieee-vis30k")


def article(path):
    blocks = ["@import listings\n@article zh-CN\n@page 595 842 42 1 10\n@page 280 540 20 1 10"]
    fence = None
    count = 0
    for line in path.read_text(encoding="utf8").splitlines():
        if line.startswith(("~~~", "```")):
            if fence is None:
                count += 1
                fence = line[:3]
                code = [f":::code #example{count} {line[3:] or 'text'}"]
            else:
                blocks.append("\n".join([*code, ":::"]))
                fence = None
        elif fence:
            code.append(line)
        elif line.strip():
            line = re.sub(r"\[([^]]+)\]\([^)]+\)", r"\1", line)
            line = re.sub(r"^(#{2,6} )\d+(?:\.\d+)*\.? +", r"\1", line)
            line = line.replace("**", "").replace("`", "")
            line = line.translate(str.maketrans("<>@$", "＜＞＠＄"))
            if line.startswith("|") and blocks[-1].startswith("|"):
                blocks[-1] += "\n" + line
            else:
                blocks.append(line)
    if fence:
        raise ValueError(f"Open code block in {path}")
    return "\n\n".join(blocks)


def check_article(doc, source):
    lines = [line.strip() for page in doc for line in page.get_text().splitlines()
             if line.strip()]
    for line in lines:
        if line[0] in "，。；：！？、）》】”" or line[-1] in "（《【“":
            raise ValueError(f"Forbidden punctuation at line boundary: {line}")

    def letters(text):
        return re.findall(r"[A-Za-z\u4e00-\u9fff]", text)

    raw = source.read_text(encoding="utf8")
    text = "".join(lines)
    # Only remove a repeated header when it also occurs in the source table.
    for header in re.findall(r"^\|(.+)\| *\n\|[-: |]+\|", raw, re.M):
        label = "".join(header.split("|")).replace(" ", "")
        text = text.replace(label + "续表", "")
    if text.count("代码清单") != len(re.findall(r"^(?:~~~|```)\w+", raw, re.M)):
        raise ValueError("Missing code listing")
    # Link destinations are metadata. All visible letters, including fenced
    # source and navigation labels, must survive in reading order.
    visible = re.sub(r"\[([^]]+)\]\([^)]+\)", r"\1", raw)
    if not lines or letters(text.replace("代码清单", "")) != letters(visible):
        raise ValueError("Missing or reordered article text")


def check_paper(doc):
    refs = next(page - 1 for _, title, page in doc.get_toc()
                if title.lower().split()[-1:] == ["references"])
    links = [link["page"] for page in doc for link in page.get_links()
             if link["kind"] == fitz.LINK_GOTO]
    if any(not 0 <= n < len(doc) for n in links) or not any(n >= refs for n in links):
        raise ValueError("Invalid destination or missing link to references")
    if not any(page.get_image_info() for page in doc):
        raise ValueError("Missing figures")
    for page in doc:
        middle = page.rect.width / 2
        words = page.get_text("words")
        if sum(w[2] < middle for w in words) > 80 and sum(w[0] > middle for w in words) > 80:
            # Require a clear gutter across most lines.
            if sum(w[0] < middle < w[2] for w in words) < 5:
                return
    raise ValueError("No two-column body page")


def check_paper_layout(doc, case):
    text = "\n".join(page.get_text() for page in doc)
    if " DOI\n" in text or "DOI 10." not in text:
        raise ValueError("Detached or missing DOI label")
    if case == "acm-agentstop":
        if "performance/\npowermetrics.html" not in text and "performance/powermetrics.html" not in text:
            raise ValueError("Detached URL extension in AgentStop footnote")
        names = ("Dzung Pham", "Kleomenis Katevas", "Ali Shahin Shamsabadi", "Hamed Haddadi")
        first, second, third, fourth = (doc[0].search_for(name)[0] for name in names)
        middle = doc[0].rect.width / 2
        if not (first.y0 == second.y0 < third.y0 == fourth.y0 and
                max(first.x1, third.x1) < middle < min(second.x0, fourth.x0)):
            raise ValueError("Expected two rows of paired authors")
        if doc[0].search_for("Pham et al.") or not doc[1].search_for("Pham et al."):
            raise ValueError("Conference header leaked into front matter or disappeared")
        # The old panel conversion substituted a 677x54 legend for data.
        # Check the actual embedded image streams, independently of pagination.
        embedded = {img["digest"] for page in doc
                    for img in page.get_image_info(hashes=True)}
        plot = fitz.Pixmap(str(ROOT / "papers" / case / "figures" / "fig-logprob_dist_swebench.png"))
        if plot.height < plot.width * .9 or not any(
                img["digest"] == plot.digest and fitz.Rect(img["bbox"]).height >= 220
                for page in doc for img in page.get_image_info(hashes=True)):
            raise ValueError("AgentStop figure 7 missing or compressed")
        for name in ("qa", "swebench"):
            path = ROOT / "papers" / case / "figures" / f"fig-{name}_energy_vs_utility.png"
            pix = fitz.Pixmap(str(path))
            if pix.height < pix.width / 2 or pix.digest not in embedded:
                raise ValueError(f"Incomplete AgentStop plot group: {name}")
        return
    page = next(p for p in doc if p.search_for("Image Data Collection"))
    if not page.search_for("Our collection"):
        raise ValueError("Missing collection paragraph")
    if any(line.strip() == "Our" for line in page.get_text().splitlines()):
        raise ValueError("Isolated first word in collection paragraph")
    # A following spanning panel set used to close both columns at 58%.
    for right in (False, True):
        if not any(w[3] > page.rect.height * .80 and (w[0] > page.rect.width / 2) == right
                   for w in page.get_text("words")):
            raise ValueError("VIS30K body stopped early before a spanning panel set")


def run(cli, folder, case, fonts):
    book = folder / "case.typs"
    pdf = folder / "case.pdf"
    options = []
    if case in ARTICLES:
        options = ["--style", ROOT / "examples/technical.scss"]
        source = ROOT / "docs" / f"{case}.zh-CN.md"
        path = folder / "article.md"
        path.write_text(article(source), encoding="utf8")
        sizes = ("595x842", "280x540")
    else:
        base = ROOT / "papers" / case
        path = base / "paper.md"
        options = ["--style", base / (case.split("-")[0] + ".scss"),
                   "--bib", base / "references.bib"]
        sizes = ("612x792",)
    subprocess.run([cli, "build", path, book, *options, *fonts], check=True)
    for size in sizes:
        print(case, size, flush=True)
        result = subprocess.run([cli, "export", book, pdf, "--target", size, "--format", "pdf"],
                                check=True, stderr=subprocess.PIPE, text=True)
        with fitz.open(pdf) as doc:
            if not len(doc) or doc.is_repaired:
                raise ValueError("Invalid PDF")
            if case in ARTICLES:
                if "duplicate_number" in report(case, size, doc, result.stderr)["counts"]:
                    raise ValueError("Repeated heading number")
                if case == "FORMAT" and size == "280x540":
                    positions = [r.x0 for page in doc for r in page.search_for("跨设备约束")]
                    if not positions or not all(80 <= x <= 115 for x in positions):
                        raise ValueError(f"Unexpected label width: {positions}")
                    contents = "".join(page.get_text() for page in doc)
                    if contents.count("续表") < 2 or "(continued)" in contents:
                        raise ValueError("Missing localized table headers")
                if case == "IR":
                    contents = "".join(page.get_text() for page in doc)
                    if ('#include <typiset/typiset.hpp>' not in contents or
                            'std::cerr << "请检查 UTF-8 编码。' not in contents.replace("\n", "")):
                        raise ValueError("Broken code extraction")
                    if size == "280x540":
                        if "编码。" not in contents:
                            raise ValueError("Split short Chinese token in code")
                        wrapped = [r for page in doc for r in page.search_for("typiset::format_diagnostic(report)")]
                        if not wrapped or not 60 <= wrapped[0].x0 <= 66:
                            raise ValueError("Split or misaligned code continuation")
                    spans = [span for page in doc for block in page.get_text("rawdict", flags=0)["blocks"]
                             for line in block["lines"] for span in line["spans"]
                             if any(token in "".join(c["c"] for c in span["chars"])
                                    for token in ("#include", "std::cerr"))]
                    if not spans:
                        raise ValueError("Missing code spans")
                    for span in spans:
                        xs = [c["origin"][0] for c in span["chars"]]
                        if any(abs(b - a - .6 * span["size"]) > .1 for a, b in zip(xs, xs[1:])):
                            raise ValueError("Nonuniform code pitch")
                check_article(doc, source)
            else:
                check_paper(doc)
                check_paper_layout(doc, case)
                caption, header = (("Summary of Qwen3", "valid runs") if case.startswith("acm")
                                   else ("image class distribution", "Area and circles"))
                if not any(0 < row.y0 - title.y1 < 60 for page in doc
                           for title in page.search_for(caption) for row in page.search_for(header)):
                    raise ValueError(f"{case}: table header separated from caption")


def check_mixed_spacing(cli, folder, fonts):
    source, book, pdf = (folder / f"mixed.{ext}" for ext in ("md", "typs", "pdf"))
    source.write_text("@page 420 420 24 1 12\n\n文A 文é 文×", encoding="utf8")
    subprocess.run([cli, "build", source, book, *fonts], check=True)
    subprocess.run([cli, "export", book, pdf, "--target", "420x420", "--format", "pdf"], check=True)
    with fitz.open(pdf) as doc:
        page = doc[0]
        for text, expected in (("文A", 13.2), ("文é", 13.2), ("文×", 12)):
            pair = page.search_for(text)[0]
            step = page.search_for(text[1])[0].x0 - pair.x0
            if abs(step - expected) > .05:
                raise ValueError(f"Unexpected spacing in {text}: {step}")


if __name__ == "__main__":
    cli, group, *fonts = sys.argv[1:]
    if group == "articles":
        with tempfile.TemporaryDirectory() as temp:
            check_mixed_spacing(cli, Path(temp), fonts)
    for case in {"articles": ARTICLES, "papers": PAPERS}[group]:
        with tempfile.TemporaryDirectory() as temp:
            run(cli, Path(temp), case, fonts)
