"""Check project include paths, including indirect dependencies through headers."""
import argparse
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
INCLUDE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.MULTILINE)
COMPILER = {
    "compiler_internal.hpp", "native_module.hpp", "host_grammar.hpp",
    "numeric.hpp", "i18n.hpp", "units.hpp", "cff_to_glyf.hpp",
    "bibliography.hpp", "bib_text.hpp", "quickjs.h", "scripts.hpp",
    "sass.h", "sass2scss.h",
}
ADAPTERS = {"native_syntax.cpp", "script_runtime.cpp", "package_natives.cpp"}
TEXT = {"paragraph.cpp", "unicode_wrap.cpp", "text_metrics.cpp", "shaping.cpp"}
COMPOSITION = {
    "article_layout.hpp", "pagination.hpp", "pagination_memo.hpp",
    "measurements.hpp", "block_layout.hpp", "grid.hpp",
}
STORAGE = {"book.cpp", "objects.cpp", "format.cpp", "publication.cpp", "search_segment.cpp"}
STORAGE_HEADERS = {"book_frames.hpp", "book_records.hpp", "objects.hpp", "zstd.h"}


def check(root, engine, compiler, cli=frozenset()):
    files = {p.resolve() for folder in ("src", "include")
             for p in (root / folder).rglob("*") if p.suffix in {".cpp", ".hpp"}}
    public = {p for p in files if root / "include" in p.parents}
    private = files - public
    graph = {}
    errors = set()
    sources = engine | compiler | cli
    for path in private:
        if path.suffix == ".cpp" and path not in sources:
            errors.add(f"Missing target for {path.name}")
    for path in (engine & compiler) | (compiler & cli) | (cli & engine):
        errors.add(f"Multiple targets for {path.name}")

    for path in files:
        graph[path] = []
        for name in INCLUDE.findall(path.read_text(encoding="utf-8")):
            candidates = (path.parent / name, root / "include" / name, root / name, root / "src" / name)
            resolved = (candidate.resolve() for candidate in candidates)
            dest = next((candidate for candidate in resolved if candidate in files), Path(name))
            graph[path].append(dest)
            if dest.suffix == ".cpp":
                errors.add(f"{path.name} includes implementation {dest}")
            if path in public and dest in private:
                errors.add(f"Private dependency in public header {path.name} -> {dest.name}")

    def traverse(path, stack, seen, forbidden):
        chain = stack + [path]
        if path in stack or path.name in forbidden:
            reason = "cycle" if path in stack else "forbidden dependency"
            errors.add(reason + ": " + " -> ".join(p.name for p in chain))
            return
        if path in seen:
            return
        seen.add(path)
        for child in graph.get(path, ()):
            traverse(child, chain, seen, forbidden)

    pdf = {p.name for p in files if p.name.startswith("pdf_") and p.suffix == ".hpp"}
    for source in sources | public:
        if source not in files:
            errors.add(f"Missing project source {source}")
            continue
        forbidden = set()
        if source in engine or source in public:
            forbidden.update(COMPILER)
        if source.name not in ADAPTERS:
            forbidden.add("quickjs.h")
        if not source.name.startswith("pdf"):
            forbidden.update(pdf)
        if source.name not in STORAGE:
            forbidden.update(STORAGE_HEADERS)
        if source.name not in {"book.cpp", "publication.cpp"}:
            forbidden.update({"book_frames.hpp", "zstd.h"})
        if (source in compiler or source in cli or source.name in STORAGE
                or source.name in TEXT or source.name.startswith("pdf")):
            forbidden.update(COMPOSITION)
        traverse(source, [], set(), forbidden)
    return sorted(errors)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--engine", nargs="+", required=True)
    parser.add_argument("--compiler", nargs="+", required=True)
    parser.add_argument("--cli", nargs="+", default=[])
    args = parser.parse_args()
    def paths(names):
        return {(ROOT / path).resolve() for path in names}

    problems = check(ROOT, paths(args.engine), paths(args.compiler), paths(args.cli))
    if problems:
        raise SystemExit("\n".join(problems))
