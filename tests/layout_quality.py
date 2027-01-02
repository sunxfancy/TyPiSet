"""Report the fraction of pages free of observed layout defects."""
from collections import defaultdict
import json
import re


def semantic_break(lines):
    if lines and re.fullmatch(r"\d{1,4}\.", lines[-1].strip()):
        return "stranded_section"
    if lines and lines[-1].strip().lower() in {"for", "or", "and", "where", "thus", "hence", "in", "if", "then"}:
        return "orphan_math_intro"


def assess(doc, log, textbook=False):
    issues = defaultdict(list)
    for kind, page in re.findall(r"warning: (runt|widow|orphan) on page (\d+)", log):
        issues[kind].append(int(page))
    for _, title, page in doc.get_toc():
        if re.match(r"^(\d+(?:\.\d+)*)\s+\1(?:\.|\s)", title):
            issues["duplicate_number"].append(page)
    fragment_tails = consecutive = run = 0
    for page in doc:
        lines = page.get_text().strip().splitlines()
        if lines and lines[-1].strip() == str(page.number + 1):
            lines.pop()
        if textbook:
            # PDF exports use a single space as ActualText for a discretionary
            # hyphen. Count only alphabetic continuations in the textbook PDFs.
            for line in lines:
                if run and re.fullmatch(r"[a-z]{1,4}[.,;:!?]?", line):
                    fragment_tails += 1
                run = run + 1 if re.search(r"[a-z] $", line) else 0
                consecutive += int(run == 3)
            if defect := semantic_break(lines):
                issues[defect].append(page.number + 1)
            if any(line.strip().endswith(". Diagram") for line in lines):
                issues["generic_caption"].append(page.number + 1)
        if not lines and not page.get_images():
            issues["blank"].append(page.number + 1)
        if any(re.search(r"\[-?\d+(?:\.\d+)?pt\]", line) for line in lines):
            issues["tex_spacing"].append(page.number + 1)
        if any(re.match(r"^(?:\d+\s+)?Chapter [IVX]+\.", line) for line in lines[-2:]):
            issues["stranded_chapter"].append(page.number + 1)
    affected = set().union(*issues.values())
    return dict(fragment_tails=fragment_tails, consecutive_hyphens=consecutive,
                small_math=log.count("warning: small-math on page "), pages=len(doc), affected=len(affected),
                clean_pct=round(100 * (1 - len(affected) / len(doc)), 2),
                counts={k: len(v) for k, v in issues.items()},
                examples={k: sorted(set(v))[:5] for k, v in issues.items()})


def report(case, size, doc, log):
    result = assess(doc, log, case in ("29785", "38769"))
    if case in ("29785", "38769"):
        margin = {"390x540": 26, "595x842": 42}[size]
        from visual_quality import baseline_changes, summarize
        result["visual"] = summarize(doc, 10 if size == "390x540" else 11)
        result["comparison"] = baseline_changes(case, size, result["visual"])
        result["tail_fill_pct"] = chapter_tails(doc, margin)
    print("QUALITY", json.dumps(dict(case=case, size=size, **result)), flush=True)
    return result


def chapter_tails(doc, margin):
    """Measure the last ink before each chapter and at book end, excluding folios."""
    ends = {n - 1 for _, title, n in doc.get_toc() if title.startswith("Chapter ") and n > 1}
    ends.add(len(doc))
    fill = {}
    for n in sorted(ends):
        page = doc[n - 1]
        height = page.rect.height
        # Count diagrams and formula outlines as well as text. The page number
        # is the only running element in the two textbook fixtures.
        bottom = max((rect[3] for kind, rect in page.get_bboxlog()
                      if kind in ("fill-text", "fill-path", "fill-image")
                      and rect[1] < height - margin), default=margin)
        fill[n] = round(100 * (bottom - margin) / (height - 2 * margin), 1)
    return fill
