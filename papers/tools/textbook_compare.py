"""Build an offline page viewer from the original and exported textbook PDFs."""
from collections import Counter, defaultdict
import json
from pathlib import Path
import re
import sys
import unicodedata

import fitz


def phrases(page):
    text = unicodedata.normalize("NFKC", page.get_text()).lower()
    words = re.findall("[a-z]{2,}", re.sub(r"-\s*\n", "", text))
    return set(zip(words, words[1:], words[2:], words[3:]))


def render(doc, folder, prefix):
    for page in doc:
        path = folder / f"{prefix}-{page.number+1}.png"
        scale = 790 / page.rect.width
        page.get_pixmap(matrix=fitz.Matrix(scale, scale), colorspace=fitz.csGRAY).save(path)
        yield page.number+1, phrases(page)


def compare(books, output, case):
    source = Path(__file__).resolve().parents[2] / 'tests' / 'corpus' / (case+'.pdf')
    index = defaultdict(list)
    folder = output / case
    folder.mkdir(exist_ok=True, parents=True)
    with fitz.open(source) as doc:
        data = {'pages': len(doc)}
        for n, keys in render(doc, folder, 'source'):
            for key in keys:
                index[key].append(n)
    for size in ('390x540', '595x842'):
        matches = []
        with fitz.open(books / f"{case}-{size}.pdf") as doc:
            for n, keys in render(doc, folder, size):
                counts = Counter(index[k][0] for k in keys if len(index[k]) == 1)
                hits = sorted(counts.items(), key=lambda x: (-x[1], x[0]))
                matches.append([[p,c] for p,c in hits[:4] if c >= 3])
        data[size] = matches
        print(case, size, sum(map(bool,matches)), len(matches), flush=True)
    return data


if __name__ == '__main__':
    books, output = map(Path, sys.argv[1:3])
    data = {case:compare(books, output, case) for case in ('29785','38769')}
    if len(sys.argv) == 4:
        for line in Path(sys.argv[3]).read_text(encoding='utf8').splitlines():
            if 'QUALITY {' in line:
                row = json.loads(line.split('QUALITY ',1)[1])
                if row['case'] in data and 'visual' in row:
                    data[row['case']].setdefault('visual', {})[row['size']] = row['visual']
    template = Path(__file__).with_suffix('.html').read_text(encoding='utf8')
    (output/'index.html').write_text(template.replace('/*DATA*/',json.dumps(data)),encoding='utf8')
