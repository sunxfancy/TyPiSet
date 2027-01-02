"""Geometry diagnostics for the single-column native textbook PDFs."""
import re
from itertools import groupby
from statistics import median, pvariance


def rivers(rows, em):
    # Track the common horizontal opening, so a chain cannot drift through ink.
    active = []
    for y, gaps in rows:
        current = []
        for left, right in gaps:
            if right - left < .27 * em:
                continue
            best = (1, left, right, y, y)
            for count, a, b, start, last in active:
                lo, hi = max(a, left), min(b, right)
                if .8 * em <= y - last <= 1.6 * em and hi - lo >= .15 * em:
                    best = max(best, (count + 1, lo, hi, start, y))
            current.append(best)
            if best[0] == 4:
                yield [round(v, 1) for v in (*best[1:3], best[3], y)]
        active = current


def formula_gaps(log, width, em, tags=()):
    # Native math is drawn as contiguous filled paths. Exclude inline groups,
    # decorative rules and groups with no nearby text on either side.
    text = [r for kind, r in log if kind == 'fill-text' and r[3] > r[1]
            and not any(x0-2 <= r[0] and r[2] <= x1+2 and y0 <= (r[1]+r[3])/2 <= y1
                        for x0, y0, x1, y1 in tags)]
    for kind, group in groupby(log, lambda item: item[0]):
        if kind != 'fill-path':
            continue
        boxes = [r for _, r in group]
        if len(boxes) < 3:
            continue
        left, right = min(r[0] for r in boxes), max(r[2] for r in boxes)
        if abs(left + right - width) > 2 * em:
            continue
        top, bottom = min(r[1] for r in boxes), max(r[3] for r in boxes)
        if bottom - top < .45 * em or any(top < (r[1]+r[3])/2 < bottom for r in text):
            continue
        above = [r[3] for r in text if (r[1]+r[3])/2 <= top]
        below = [r[1] for r in text if (r[1]+r[3])/2 >= bottom]
        if above and below:
            before, after = (top-max(above))/em, (min(below)-bottom)/em
            if max(before, after) <= 3:
                yield before, after, top


def measure(page, em, stats=None):
    rows, spaces = [], []
    tokens = page.get_text('words')
    tags = [w[:4] for w in tokens if re.fullmatch(r"\(\d+'*\)", w[4])
            and w[0] > page.rect.width * .8]
    log = page.get_bboxlog()
    if stats is not None:
        margin = 26 if em == 10 else 42
        bottom = max((r[3] for _, r in log if r[1] < page.rect.height - margin), default=margin)
        stats['fill'].append((bottom-margin)/(page.rect.height-2*margin))
        for x0, y0, x1, y1 in tags:
            if abs(x1 - page.rect.width + margin) <= 2:
                stats['aligned_tags'] += 1
    for _, group in groupby(tokens, key=lambda w: w[5:7]):
        words = list(group)
        gaps = [(a[2], b[0]) for a, b in zip(words, words[1:])
                if a[4].strip('.,;:!?()“”').isalpha() and b[4].strip('.,;:!?()“”').isalpha()
                and 0 < b[0] - a[2] < em]
        if len(gaps) < 3:
            gaps = []
        rows.append((words[0][1], gaps))
        spaces.extend((b-a)/em for a, b in gaps)
    return spaces, list(rivers(rows, em)), list(formula_gaps(log, page.rect.width, em, tags))


def summarize(doc, em):
    spaces, tracks, formulas = [], [], []
    stats = dict(fill=[], aligned_tags=0)
    for page in doc:
        gaps, rivers_found, displays = measure(page, em, stats)
        spaces.extend(gaps)
        tracks.extend([page.number+1, *r] for r in rivers_found)
        formulas.extend((a, b, page.number+1, y) for a, b, y in displays)
    return dict(page_density_variance=round(pvariance(stats['fill']), 5),
                aligned_tags=stats['aligned_tags'], word_gaps=len(spaces), variance_em2=round(pvariance(spaces), 5) if spaces else None,
                rivers=len(tracks), river_examples=tracks[:10], displays=len(formulas),
                above_em=round(median(a for a, *_ in formulas), 3) if formulas else None,
                below_em=round(median(b for _, b, *_ in formulas), 3) if formulas else None,
                tight=sum(min(a,b) < .25 for a,b,_,_ in formulas),
                closest=[[n,round(y,1),round(a,2),round(b,2)] for a,b,n,y in
                         sorted(formulas,key=lambda f:min(f[:2]))[:5]])


def baseline_changes(case, size, measured):
    """Compare like editions and sizes without hiding missing observations."""
    from pathlib import Path
    import json
    path = Path(__file__).with_name("visual_baseline.json")
    baseline = json.loads(path.read_text(encoding="utf8"))[case][size]
    differences = {key: round(measured[key] - old, 5) if measured[key] is not None else None
                   for key, old in baseline.items()}
    failures = [key for key, value in differences.items() if value is None]
    for key in ("word_gaps", "displays"):
        if differences[key] is not None and measured[key] < .95 * baseline[key]:
            failures.append(key)
    if (differences["variance_em2"] is not None and
            measured["variance_em2"] > 1.05 * baseline["variance_em2"]):
        failures.append("variance_em2")
    for key in ("above_em", "below_em"):
        if differences[key] is not None and abs(differences[key]) > .15:
            failures.append(key)
    if differences["rivers"] is not None and differences["rivers"] > 1:
        failures.append("rivers")
    if differences["tight"] is not None and differences["tight"] > 0:
        failures.append("tight")
    return dict(delta=differences, regressions=failures)
