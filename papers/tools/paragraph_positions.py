"""Compare body paragraph starts from expanded LaTeX against two PDF directories.

Input .tex files contain the document body with comments and inputs resolved.
Each PDF shares the source stem. Output includes unresolved rows for review.
"""
import argparse
import csv
import difflib
import re
import unicodedata
from collections import defaultdict
from pathlib import Path

import pymupdf

if __package__:
    from .latex_items import item_labels
else:
    from latex_items import item_labels


def letters(text):
    return re.sub('[^a-z]', '', unicodedata.normalize('NFKC', text).lower())


def paragraphs(body):
    body = re.sub(r'\\textcolor\{[^{}]+\}', '', body)
    # Command declarations may contain nested formatting and parameters.
    group = r'[^{}]'
    for _ in range(4):
        group = r'(?:[^{}]|\{' + group + r'*\})'
    body = re.sub(r'\\(?:newcommand|providecommand|setlength)\*?\s*\{\\\w+\}(?:\s*\[[^]]*\])*\s*'
                  r'\{' + group + r'*\}', ' ', body)
    # Counter definitions and a standalone spanning title are not prose.
    body = re.sub(r"\\setcounter\{[^{}]+\}\{[^{}]*\}|\\renewcommand\{\\\w+\}(?:\[\d+\])?\{(?:[^{}]|\{[^{}]*\})*\}", " ", body)
    body = re.sub(r"\\onecolumngrid\s*\\begin\{center\}\s*\{\\large\s*\\bf\s+[^{}]+\}\s*\\end\{center\}", "\n\n", body)
    body = body.split(r'\maketitle', 1)[-1]
    body = re.sub(r'\\section\*?\{(?:References|Bibliography)\}.*?'
                  r'(?=\\appendix\b|\\section\b|\Z)', '', body, flags=re.S | re.I)
    body = re.sub(r'\\begin\{(frontmatter|keywords?|algorithm\*?|abstract|IEEEkeywords|'
                  r'thebibliography|verbatim|lstlisting|tikzpicture|tabular\*?)\}.*?'
                  r'\\end\{\1\}', '\n', body, flags=re.S)
    # Floats embedded between sentences do not end a paragraph. Keep the
    # actual blank lines around them, without adding a new one.
    body = re.sub(r'\\begin\{((?:figure|table)\*?)\}.*?\\end\{\1\}', r'\\relax ', body, flags=re.S)
    # Preserve explicit blank lines before removing inline commands or displays.
    body = re.sub(r'\n[ \t]*\n', r'\n\n', body)
    # List references can distinguish otherwise identical sentence starts.
    # Hold the printed labels until after testing for body prose so a bare
    # reference such as "(iii)" cannot create an extra paragraph.
    labels = item_labels(body)
    markers = {}

    def keep_item(match):
        label = labels.get(match[1])
        if not label:
            return match[0]
        token = f"\ue000{len(markers)}\ue001"
        markers[token] = label
        return token

    if labels:
        body = re.sub(r'\\ref\{([^{}]+)\}', keep_item, body)
    body = re.sub(r'(?<!\n)\n(?!\n)', ' ', body)
    body = re.sub(r'\\(?:label|bibliography|bibliographystyle|input|include|vspace|'
                  r'footnotetext|footnote|(?:[cp]?[Cc]ite|ref|eqref)\w*)\*?(?:\[[^]]*\])*'
                  r'\{(?:[^{}]|\{[^{}]*\})*\}', ' ', body)
    body = re.sub(r'\\(?:chapter|(?:sub)*section|(?:sub)?paragraph)\*?'
                  r'(?:\[[^]]*\])?\{(?:[^{}]|\{[^{}]*\})*\}', '\n\n', body)
    body = re.sub(r'\\(?:begin|end)\{subequations\}', ' ', body)
    body = re.sub(r'\\begin\{(eqnarray\*?|equation\*?|align\*?|gather\*?|multline\*?|displaymath)'
                  r'\}.*?\\end\{\1\}|\\\[.*?\\\]', ' ', body, flags=re.S)
    body = re.sub(r'\\(?:begin|end)\{[^{}]*\}(?:\[[^]]*\])?|\\(?:par|item)\b',
                  '\n\n', body)
    # Match adjacent inline formulas before treating a pair of dollars as a display.
    body = re.sub(r"\\\$|\$\$.*?\$\$|\$(?:\\\$|[^$\n])*?\$", " ", body, flags=re.S)
    for part in re.split(r"\n\s*\n", body):
        part = re.sub(r'\\\(.*?\\\)', ' ', part, flags=re.S)
        part = re.sub(r'\\[a-zA-Z]+\*?|[{}]', '', part)
        if re.search('[a-zA-Z]{2}', part):
            if markers:
                part = re.sub(r'\ue000\d+\ue001', lambda m: markers.get(m[0], m[0]), part)
            yield ' '.join(part.split())


def index(path, headings=(), titles=()):
    return line_indexes(path, headings, titles)[0]


def line_indexes(path, headings=(), titles=()):
    lines, prose = [], []
    items = defaultdict(list)
    definitions = defaultdict(set)
    with pymupdf.open(path) as doc:
        for page in doc:
            bullet = None
            for block in page.get_text('rawdict', flags=0)['blocks']:
                for line in block.get('lines', []):
                    if line['dir'] != (1, 0):
                        continue
                    spans = line['spans']
                    chars = [c for span in spans for c in span['chars']]
                    # A run-in heading may share a line with the first body
                    # word. Only split at a font change after an exact source
                    # heading, then measure the first non-space glyph.
                    offset = 0
                    for i, (prev, span) in enumerate(zip(spans, spans[1:]), 1):
                        offset += len(prev['chars'])
                        if prev['font'] == span['font']:
                            continue
                        prefix = ''.join(c['c'] for c in chars[:offset]).strip()
                        numbered = re.fullmatch(r'(?i)(?:Proof of )?(?:Lemma|Definition|Example|Theorem|Corollary|Proposition|Question|Open Problem|Remark|Assumption) \d+(?:\.\d+)*(?: \([^()]+\))?\.', prefix)
                        if letters(prefix) in headings or numbered or (re.match(r"^\d+\.", prefix) and letters(prefix) in titles):
                            chars = chars[offset:]
                            spans = spans[i:]
                            break
                    # Math outlines carry invisible TeX for copy/paste.
                    # Exclude it from prose matching, retaining the original
                    # origin even when a formula starts the paragraph.
                    visible = [(span['font'].split('+')[-1], ''.join(c['c'] for c in span['chars']))
                               for span in spans if span.get('alpha') != 0]
                    raw = ''.join(value for _, value in visible).lstrip()
                    text = letters(raw)
                    # Fractions can split a bulleted line across PDF blocks.
                    # Only adjacent fragments near the marker baseline share
                    # its origin. Never carry it across columns or pages.
                    if not raw:
                        continue
                    x, y = next(c['origin'] for c in chars if not c['c'].isspace())
                    if raw.startswith('•'):
                        bullet = (x, y, spans[0]['size'])
                    if bullet:
                        bx, by, em = bullet
                        if (0 <= x - bx <= 12 * em and abs(y - by) <= .55 * em
                                and (x < page.rect.width / 2) == (bx < page.rect.width / 2)):
                            x, y = bx, by
                        else:
                            bullet = None
                    if text:
                        pos = (page.number + 1, x >= page.rect.width / 2, x, y)
                        lines.append((text, pos))
                        # Source prose omits inline math. Keep the original
                        # line origin even if its first span was a formula.
                        plain = ''.join(
                            value for font, value in visible
                            if not re.fullmatch(r'(?:CMMI|CMSY|CMEX|MSBM|MSAM|EUSM)\d+', font))
                        # For a formula followed by a colon, the TeX prose
                        # starts at the colon. Match its complete definition
                        # exactly, retaining the bullet as the measured start.
                        if bullet and ':' in plain:
                            definition = letters(plain.partition(':')[2])
                            if len(definition) >= 12:
                                definitions[definition].add(pos)
                        # Alphabetic list markers are generated by TeX. Keep
                        # their origin, just as for a numeric marker or bullet.
                        # A displayed equation may immediately follow a list
                        # heading. Index the complete heading separately so
                        # formula glyphs cannot select a different paragraph.
                        item = re.fullmatch(
                            r'\s*(?:\((?:[a-zA-Z]|[ivxlcdmIVXLCDM]+)\)|\d+[.)])\s+([^:]+):\s*',
                            plain)
                        if item:
                            items[letters(item[1])].append(pos)
                        plain = letters(re.sub(r'^\s*\((?:[a-zA-Z]|[ivxlcdmIVXLCDM]+)\)\s+', '', plain))
                        if plain:
                            prose.append((plain, pos))
    full = prefixes(lines, titles)
    for title, positions in items.items():
        full[("item", title)] = positions
    for definition, positions in definitions.items():
        full[("definition", definition)] = tuple(positions)
    return full, prefixes(prose, titles) if prose != lines else None


def prefixes(lines, titles):
    lookup = defaultdict(list)
    for i, (line, pos) in enumerate(lines):
        # A standalone section title can repeat the opening words of the
        # following paragraph. Keep it in context but never use its baseline.
        if line in titles:
            continue
        prefix = ''.join(s for s, _ in lines[i:i + 6])[:160]
        lookup[prefix[:4]].append((prefix, pos))
        if len(prefix) >= 4:
            lookup[prefix[:3]].append((prefix, pos))
    return lookup


def locate(lookup, paragraph, length=60):
    title, colon, _ = paragraph.partition(":")
    if colon and not title.strip():
        exact = lookup.get(("definition", letters(paragraph)), ())
        if len(exact) == 1:
            return exact[0]
    if colon and len(letters(title)) >= 12:
        exact = lookup.get(("item", letters(title)), ())
        if len(exact) == 1:
            return exact[0]
    key = letters(paragraph)[:length]
    if len(key) < 8:
        return None
    scores = []
    short = re.match(r'[a-zA-Z]{3}(?:\s|\.~)', paragraph) and len(key) >= 40
    for text, pos in lookup.get(key[:3] if short else key[:4], ()):
        text = text[:length + 20]
        # Citations and formula glyphs can insert letters into a PDF prefix.
        # A heading can repeat the first word of the following paragraph.
        # Do not let a match starting on the next line tie an exact prefix.
        if text.startswith(key):
            scores.append((1.0, pos))
            continue
        blocks = difflib.SequenceMatcher(None, key, text).get_matching_blocks()
        if blocks[0].b and text[blocks[0].b:].startswith(key):
            continue
        end = max((b + n for _, b, n in blocks if n), default=0)
        score = max(sum(n for _, _, n in blocks) / max(len(key), 0.8 * end),
                    difflib.SequenceMatcher(None, key, text[:len(key)]).ratio())
        if score >= .75:
            scores.append((score, pos))
    scores.sort(reverse=True)
    if len(scores) > 1 and scores[0][0] - scores[1][0] < .05:
        if length == 60 and len(letters(paragraph)) > length:
            return locate(lookup, paragraph, 140)
        return None
    if not scores:
        return None
    return scores[0][1]


def repeated_start(lookup, text, following):
    """Disambiguate exact starts using the next source paragraph."""
    key, context = letters(text), letters(following)[:24]
    if not 8 <= len(key) <= 100 or len(context) < 20:
        return None
    candidates = [(prefix, pos) for prefix, pos in lookup.get(key[:4], ())
                  if prefix.startswith(key)]
    # Allow an intervening heading or reference label. Never use the other
    # PDF's position to break a tie or assign repeated text by proximity.
    matches = [pos for prefix, pos in candidates
               if context in prefix[len(key):len(key) + 80]]
    return matches[0] if len(matches) == 1 else None


def agrees(a, b):
    return bool(a and b and a[:2] == b[:2] and
                abs(a[2] - b[2]) <= 12 and abs(a[3] - b[3]) <= 12)


def compare(source, original, rendered, writer):
    body = source.read_text()
    headings = {letters(h) for h in re.findall(
        r'\\(?:subsubsection|paragraph|subparagraph)\*?\{([^{}]+)\}', body) if letters(h)}
    if r"\begin{proof}" in body:
        headings.add("proof")
    titles = {letters(h) for h in re.findall(
        r'\\(?:section|subsection|subsubsection)\*?\{([^{}]+)\}', body) if letters(h)}
    indexes = [line_indexes(folder / (source.stem + '.pdf'), headings, titles)
               for folder in (original, rendered)]
    used = [set(), set()]
    total = matched = passed = 0
    parts = list(paragraphs(body))
    for text in parts:
        total += 1
        pair = []
        for (lookup, plain), seen in zip(indexes, used):
            pos = locate(lookup, text)
            if pos is None and total < len(parts):
                pos = repeated_start(lookup, text, parts[total])
            if pos is None and plain:
                pos = locate(plain, text)
                if pos is None and total < len(parts):
                    pos = repeated_start(plain, text, parts[total])
            pair.append(None if pos in seen else pos)
            seen.add(pos)
        matched += all(pair)
        passed += agrees(*pair)
        writer.writerow([source.stem, total, agrees(*pair), *pair, text[:100]])
    print(source.stem, passed, '/', total, 'located', matched, flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('sources', 'original', 'rendered', 'report'):
        parser.add_argument(arg, type=Path)
    args = parser.parse_args()
    with args.report.open('w', newline='') as file:
        writer = csv.writer(file)
        writer.writerow(['paper', 'paragraph', 'aligned', 'reference', 'render', 'start'])
        for source in sorted(args.sources.glob('*.tex')):
            compare(source, args.original, args.rendered, writer)
