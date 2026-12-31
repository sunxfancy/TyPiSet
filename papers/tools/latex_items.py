"""Read simple enumerate labels directly from LaTeX source."""
import re


def item_ordinal(options: str, n: int) -> str:
    """Preserve parenthesized labels from the enumerate package."""
    match = re.fullmatch(r"\s*\[\s*(?:\\upshape\s*)?\(([aAiI1])\)\s*\]\s*", options)
    if not match:
        return str(n)
    style = match[1]
    if style.lower() == "i":
        value = ""
        for unit, symbol in ((1000, "m"), (900, "cm"), (500, "d"), (400, "cd"),
                             (100, "c"), (90, "xc"), (50, "l"), (40, "xl"),
                             (10, "x"), (9, "ix"), (5, "v"), (4, "iv"), (1, "i")):
            count, n = divmod(n, unit)
            value += symbol * count
    elif style.lower() == "a" and n <= 26:
        value = chr(96 + n)
    else:
        value = str(n)
    return "(" + (value.upper() if style.isupper() else value) + ")"


def item_labels(text: str) -> dict[str, str]:
    """Use the printed ordinal for references to numbered list items."""
    numbers = {}
    for block in re.finditer(r"\\begin\{enumerate\}(.*?)\\end\{enumerate\}", text, re.S):
        options, *items = re.split(r"\\item\b", block[1])
        for n, item in enumerate(items, 1):
            label = re.match(r"\s*\\label\{([^{}]+)\}", item)
            if label:
                numbers[label[1]] = item_ordinal(options, n)
    return numbers


def resolve_item_refs(text: str) -> str:
    numbers = item_labels(text)
    return re.sub(r"\\ref\{([^{}]+)\}", lambda m: numbers.get(m[1], m[0]), text)
