"""Read author and institution groups from common LaTeX conference classes."""
import re
import unicodedata

if __package__:
    from .convert_latex import convert_inline, replace_cmd, strip_comments, take_group, take_optional
else:
    from convert_latex import convert_inline, replace_cmd, strip_comments, take_group, take_optional


def fields(source, commands):
    for match in re.finditer(r"\\(" + commands + r")\b", source):
        _, start = take_optional(source, match.end())
        value, _ = take_group(source, start)
        if value.strip():
            yield match[1], value.strip()


def clean(value):
    value = replace_cmd(value, "thanks", 1, lambda opt, args: "")
    value = re.sub(r"\\'(?:\{([A-Za-z])\}|([A-Za-z]))",
                   lambda m: unicodedata.normalize("NFC", (m[1] or m[2]) + "\u0301"), value)
    value = value.replace(r"{\l}", "ł").replace(r"\l{}", "ł")
    value = re.sub(r"\\(?:small|textbf|texttt|institution|country)\b", "", value)
    value = re.sub(r"\\(?:qquad|quad)\b", "   ", value)
    value = re.sub(r"\s+", " ", value)
    value = value.replace(r"\{", "\ue010").replace(r"\}", "\ue011")
    return convert_inline(value, {}).replace("\ue010", "{").replace("\ue011", "}")


def bylines(source, venue):
    """Return article fields in document order, retaining shared affiliations."""
    source = strip_comments(source)
    result = []

    def emit(tag, value):
        value = clean(value)
        if value:
            result.append(f"@{tag} {value}")

    if venue == "revtex":
        groups = []
        authors, institutions = [], []
        for kind, value in fields(source, "author|affiliation"):
            if kind == "author":
                if institutions:
                    groups.append((authors, institutions))
                    authors, institutions = [], []
                authors.append(clean(value))
            else:
                institutions.append(clean(value))
        if authors:
            groups.append((authors, institutions))
        # A repeated institution per author denotes a shared numbered list.
        # Explicit groups with several authors or addresses retain their order.
        if not all(len(names) == len(units) == 1 for names, units in groups):
            for names, units in groups:
                result.append("@author " + ", ".join(names))
                result.extend("@affiliation " + unit for unit in units)
            return result
        authors = [names[0] for names, _ in groups]
        institutions = [units[0] for _, units in groups]
        if not authors:
            return []
        if len(set(institutions)) < len(authors):
            unique = list(dict.fromkeys(institutions))
            authors = [f"{name}$^{{{unique.index(inst)+1}}}$"
                       for name, inst in zip(authors, institutions)]
            institutions = [f"$^{{{i}}}$ {value}" for i, value in enumerate(unique, 1)]
        result.append("@author " + ", ".join(authors))
        result.extend("@affiliation " + inst for inst in institutions)
    elif venue == "neurips":
        for _, group in fields(source, "author"):
            for person in re.split(r"\\(?:And|AND)\b", group):
                lines = [v.strip() for v in person.split(r"\\") if v.strip()]
                if not lines:
                    continue
                name = lines.pop(0)
                while lines and lines[0].startswith(r"\textbf{"):
                    name += " " + lines.pop(0)
                emit("author", name)
                for line in lines:
                    emit("affiliation", line)
    elif venue == "sigconf":
        for kind, value in fields(source, "author|affiliation|email"):
            if kind == "affiliation":
                parts = list(fields(value, "institution|city|state|country"))
                for _, part in parts or [(kind, value)]:
                    emit("affiliation", part)
            else:
                emit("author" if kind == "author" else "affiliation", value)
    elif venue in ("aaai", "spconf", "elsarticle", "article-print"):
        commands = {"aaai": "author|affiliations", "spconf": "name|address",
                    "elsarticle": "author|affiliation", "article-print": "author|date"}
        for kind, value in fields(source, commands[venue]):
            if kind in ("name", "author"):
                emit("author", value)
                continue
            if venue == "elsarticle":
                value = re.sub(r"\b(?:organization|addressline|city|postcode|state|country)\s*=\s*", "", value)
            for line in value.split(r"\\"):
                if line != r"\today":
                    emit("affiliation", line)
    elif venue == "amsart":
        names = [clean(value) for _, value in fields(source, "author")]
        if names:
            result.append("@author " + " and ".join(names).upper())
    return result


if __name__ == "__main__":
    import argparse
    from pathlib import Path

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("venue", choices=("aaai", "amsart", "article-print", "elsarticle",
                                          "neurips", "revtex", "sigconf", "spconf"))
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    for field in bylines(args.source.read_text(encoding="utf-8"), args.venue):
        print(field)
