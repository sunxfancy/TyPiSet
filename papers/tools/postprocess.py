#!/usr/bin/env python3
"""Reapply manuscript fixes that the LaTeX converter does not yet preserve."""

from pathlib import Path
import re

ROOT = Path("/workspace/papers")


def anchors(text: str) -> set[str]:
    ids = set(re.findall(r"\{#([^}]+)\}", text))
    ids |= set(re.findall(r"@\w+ #([A-Za-z0-9_.:-]+)", text))
    ids |= set(re.findall(r"\| #([A-Za-z0-9_.:-]+)", text))
    return ids


def join_captions(text: str) -> str:
    lines = text.splitlines()
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        if line.startswith(("@figure ", "@panels ", "@table ")):
            buf = line
            i += 1
            while i < len(lines) and not lines[i].startswith("  "):
                if lines[i].strip():
                    buf += " " + lines[i].strip()
                i += 1
            out.append(buf)
            continue
        out.append(line)
        i += 1
    return "\n".join(out) + "\n"


def clean_footnotes(text: str) -> str:
    lines = [ln for ln in text.splitlines() if not (ln.startswith("[^") and ln.rstrip().endswith(":"))]
    for i, ln in enumerate(lines):
        if ln.startswith("[^") and "]:" in ln:
            if i and lines[i - 1].strip():
                lines.insert(i, "")
            break
    return "\n".join(lines) + "\n"


def post_acm() -> None:
    path = ROOT / "acm-agentstop/paper.md"
    text = path.read_text()
    text = text.replace("[#fig-power_and_temp]", "[#wide-fig-power_and_temp]")
    text = text.replace(
        "### Hyperparameter and Feature Search",
        "### Hyperparameter and Feature Search {#apd-hyperparams}",
    )
    text = text.replace("\\inputprompts\n\n", "")
    text = join_captions(text)
    text = clean_footnotes(text)
    path.write_text(text)
    missing = sorted(set(re.findall(r"\[#([A-Za-z0-9_.:-]+)\]", text)) - anchors(text))
    print("acm missing", missing)


def post_ieee() -> None:
    path = ROOT / "ieee-vis30k/paper.md"
    text = path.read_text()
    lines = text.splitlines()
    # Drop leftover author chrome before the first section.
    start = next(i for i, ln in enumerate(lines) if ln.startswith("## Introduction"))
    head = [ln for ln in lines[:start] if ln.startswith(("@", "#")) or not ln.strip()]
    text = "\n".join(head).rstrip() + "\n\n" + "\n".join(lines[start:]) + "\n"
    # Collapse the dummy-paper caption onto the figure line.
    lines = text.splitlines()
    out = []
    i = 0
    while i < len(lines):
        if lines[i].startswith("@figure #fig-dummyPaperExample"):
            out.append(
                "@figure #fig-dummyPaperExample Automatically rendered pseudo-paper pages in our training data generation with ground-truth labels."
            )
            i += 1
            while i < len(lines) and not lines[i].startswith("  figures/fig-dummyPaperExample.png"):
                i += 1
            continue
        out.append(lines[i])
        i += 1
    text = "\n".join(out) + "\n"
    repls = {
        "[#fig-dummyPaperExample-a]": "panel (a)",
        "[#fig-dummyPaperExample-b]": "panel (b)",
        "[#fig-workflow]": "the extraction workflow",
        "[#fig-imageView]": "the brick-wall view",
        "[#fig-timeline]": "the timeline view",
        "[#fig-listView]": "the paper list view",
        "\\todo[inline]this should say 'Figure' but says 'section'": "",
        "\\discretionary//": "/",
        "\\discretionary..": ".",
        "\\LaTeX": "LaTeX",
    }
    for a, b in repls.items():
        text = text.replace(a, b)
    for name in [
        "fig-IllustrativeVis",
        "fig-allYearsCount",
        "fig-app",
        "fig-carpendale",
        "fig-cleaningTools",
        "fig-compositionComplexity",
        "fig-vis30k-timeline",
        "table-imageDistirbution",
    ]:
        text = text.replace(f"[#{name}]", f"[#wide-{name}]")
    text = text.replace("## Introduction", "## Introduction {#sec-introduction}")
    text = text.replace("## Related Work", "## Related Work {#sec-relatedwork}")
    text = text.replace("## Dataset Description", "## Dataset Description {#sec-dataset}")
    text = text.replace(
        "## Figure and Table Collection Procedure",
        "## Figure and Table Collection Procedure {#sec-algorithm}",
    )
    text = text.replace(
        "## VISImageNavigator (VIN): Exploring Figures and Tables in The Literature",
        "## VISImageNavigator (VIN): Exploring Figures and Tables in The Literature {#sec-tools}",
    )
    text = text.replace("## Discussion and Conclusion", "## Discussion and Conclusion {#sec-conclusion}")
    text = text.replace("## A. Databases", "## A. Databases {#app-databases}")
    text = join_captions(text)
    text = clean_footnotes(text)
    path.write_text(text)
    missing = sorted(set(re.findall(r"\[#([A-Za-z0-9_.:-]+)\]", text)) - anchors(text))
    print("ieee missing", missing)


if __name__ == "__main__":
    post_acm()
    post_ieee()
