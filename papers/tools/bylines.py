"""Read author and institution groups from common LaTeX conference classes."""
import json
from pathlib import Path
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


SCHEMAS = json.loads(Path(__file__).with_suffix(".json").read_text(encoding="utf-8"))


def bylines(source, schema, *, notes=None):
    """Return article fields. Pass a list to collect author notes for the body end."""
    if isinstance(schema, str):
        schema = SCHEMAS[schema]
    name = schema["name"]
    details = schema.get("details")
    commands = "|".join(re.escape(c) for c in (name, details, schema.get("contact")) if c)
    source = strip_comments(source)
    result = []

    def author(value):
        if notes is None:
            return clean(value)

        def thanks(opt, args):
            text = clean(args[0])
            if not text:
                return ""
            marker = f"[^thanks{len(notes) + 1}]"
            notes.append(f"{marker}: {text}")
            return marker

        return clean(replace_cmd(value, "thanks", 1, thanks))

    def emit(tag, value):
        value = author(value) if tag == "author" else clean(value)
        if value:
            result.append(f"@{tag} {value}")

    if schema.get("group"):
        groups = []
        authors, institutions = [], []
        for kind, value in fields(source, commands):
            if kind == name:
                if institutions:
                    groups.append((authors, institutions))
                    authors, institutions = [], []
                authors.append(author(value))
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
    elif "separators" in schema:
        separators = "|".join(map(re.escape, schema["separators"]))
        for _, group in fields(source, commands):
            for person in re.split(r"\\(?:" + separators + r")\b", group):
                lines = [v.strip() for v in person.split(r"\\") if v.strip()]
                if not lines:
                    continue
                name = lines.pop(0)
                while lines and lines[0].startswith(r"\textbf{"):
                    name += " " + lines.pop(0)
                emit("author", name)
                for line in lines:
                    emit("affiliation", line)
    elif "join" in schema:
        names = [author(value) for kind, value in fields(source, commands) if kind == name]
        if names:
            result.append("@author " + schema["join"].join(names))
    else:
        parts = "|".join(map(re.escape, schema.get("parts", [])))
        keys = "|".join(map(re.escape, schema.get("keys", [])))
        for kind, value in fields(source, commands):
            if kind == name:
                emit("author", value)
                continue
            if kind == details and keys:
                value = re.sub(r"\b(?:" + keys + r")\s*=\s*", "", value)
            nested = list(fields(value, parts)) if parts and kind == details else []
            for _, group in nested or [(kind, value)]:
                for line in group.split(r"\\"):
                    if line.strip() != r"\today":
                        emit("affiliation", line)
    return result


if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("venue", choices=sorted(SCHEMAS))
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    notes = []
    for field in bylines(args.source.read_text(encoding="utf-8"), args.venue, notes=notes):
        print(field)
    for note in notes:
        print()
        print(note)
