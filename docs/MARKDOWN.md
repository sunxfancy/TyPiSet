# TyPiSet Markdown

[简体中文](MARKDOWN.zh-CN.md) · [Documentation](README.md) · [Host grammar](PARSER.md) · [Project](../README.md)

**Draft 0.1 · Authoring language**. TyPiSet Markdown is a document language with a fixed host grammar and JavaScript-extensible commands. The host owns headings, paragraphs, math, tables, figures, XML and directive boundaries. Packages own the bodies of `@command` and `:::command` invocations, and the syntax of their own directives and inline forms. The reader never runs JavaScript. This draft describes the compiler as implemented. The [host grammar](PARSER.md) records the generic header productions. The [format draft](FORMAT.md) describes the binary document.

## 1. A host language with JS commands

A manuscript is UTF-8 Markdown. The compiler first runs an optional build script, then expands package commands in QuickJS, then lowers the result to layout blocks.

1. **Host Markdown** recognizes structure that every document shares: imports, article fields, page profiles, ATX headings, paragraphs, display math, pipe tables, standalone images and a small XML subset.
2. **Package commands** occupy a whole line or a bounded body. The host decides the form (`line`, `indent`, `fence` or `document`) and passes one invocation to a JS `parse` function. The package returns typed nodes. Those nodes re-enter styles and references. Their text is not reparsed as host Markdown.
3. **Build-time JS** is the only extension point. `--package` registers an ES module by file name. `@import` loads a registered name. `--script` may rewrite the source string and register commands eagerly. Imports never open a path written in Markdown.

Ordinary prose never selects a parser. A paragraph that starts with `@` is a directive only when the host or a loaded package owns that name.

```md
@import listings
@import units

# Notes

The bound is $M$. See [#limit].

@theorem #limit Mean bound
  The mean is at most $M$.

@convert 72 km/h -> m/s

:::code Sample
print("[#limit]")
:::
```

## 2. Source rules

Input is UTF-8 with an optional BOM. LF, CRLF and CR become LF. C0 controls other than line endings and tabs are rejected. Limits are 16 MiB and 200,000 lines. XML nesting and TeX brace depth are capped at 64. A table has at most 16 columns. Header diagnostics count lines and columns from one. An `expanded line` number refers to the stream after package expansion.

Leading indentation is significant for commands and fences. Horizontal whitespace around directive headers is otherwise ignored. See the [parser tests](../tests/parser.cpp).

## 3. Document order

Blank lines at the start are skipped. Then the following order is required:

1. Zero or more `@import` lines.
2. Optional `@document command` as the first content line, which consumes the rest of the file.
3. Optional `@article` or `@article zh-CN`. `@cite-style` may follow immediately.
4. Optional `@set` lines, which must precede package commands.
5. Body content: `@page`, headings, paragraphs, math, tables, images, XML and package commands.

`@article` after any other content is an error. Imports after content are an error.

## 4. Host blocks

### 4.1 Headings and paragraphs

An ATX heading is one to six `#` characters, then a space or tab, then the title. A single `#` is the document title (`h1`). `##` opens a `section` containing `h2`. Deeper headings open nested `subsection` elements. Article mode numbers `##` and below and rejects skipped levels.

A heading may end with `{#id}`. The identifier is 1–96 characters from letters, digits, `_`, `.`, `:` and `-`.

Adjacent non-blank lines join into one paragraph. Chinese lines join without an extra space. A blank line ends the paragraph. Soft breaks inside a paragraph become spaces.

CommonMark lists, block quotes, indented code, setext headings and thematic breaks are ordinary paragraph text.

### 4.2 Math

Inline math uses `$...$` or `\(...\)`. A `$` followed by a space is literal. `\$` is a literal dollar. Display math starts a line with `$$` or `\[` and ends with `$$` or `\]`. A display may span lines. `\label{key}` inside a display numbers it. `\eqref{key}` in prose resolves to that number. Unlabelled displays are unnumbered.

Package bodies that the host treats as raw (`equation`, `aligned`, `code`, `drawing`, table rows) keep TeX and listing text opaque to XML.

### 4.3 Tables and images

A pipe table row starts and ends with `|`. The header is followed by a separator whose cells are at least three dashes. Rows must keep the same column count. Cells may contain inline math. Literal `|` inside a cell is unsupported.

A standalone line `![caption](path)` is a numbered figure. Paths are relative to the manuscript directory and must stay under it. PNG and JPEG are decoded at compile time. The decoded RGB budget is 8 MiB per document.

### 4.4 XML subset

A container tag occupies its own line. A paired tag that fills a whole line is a block. Inline paired tags may sit in prose as siblings. Nested inline tags are rejected. Attribute values are quoted and may contain `>`. Comparisons such as `x < y` and TeX spans stay ordinary text.

`<ref target="id"/>` inserts a cross-reference. Block and inline text accept `id`, `class`, `ref` and `label`. Stylesheets select these elements. See [XML + CSS + Condition](CASCADE.md).

## 5. Inline markup

| Form | Meaning | Owner |
|---|---|---|
| `$...$`, `\(...\)` | Inline math | host |
| `[#id]` | Cross-reference to a heading, package anchor or XML `id` | [`refs.mjs`](../packages/refs.mjs) |
| `[##id]` | Sentence-initial cross-reference. English names are capitalised | [`refs.mjs`](../packages/refs.mjs) |
| `[#a, #b, #c]` | Grouped references, sorted and compressed | [`refs.mjs`](../packages/refs.mjs) |
| `[@key]` | Citation. Numeric by default. `(Author, year)` after `@cite-style author-year` | [`citations.mjs`](../packages/citations.mjs) |
| `[+@key]` | Narrative citation `Author (year)`. Requires author-year style | [`citations.mjs`](../packages/citations.mjs) |
| `[@key author]`, `[@key year]` | Author only, or the year in parentheses | [`citations.mjs`](../packages/citations.mjs) |
| `<tag>...</tag>` | One inline XML element | host |
| `<ref target="id"/>` | Cross-reference | host |

`**bold**`, `*italic*`, `` `code` ``, `[text](url)` and autolinks are literal text. Use XML plus a stylesheet, or a package, when a face change is required.

## 6. Article fields

After `@article`, the first heading must be a single `#` title. Optional one-line fields `@author`, `@affiliation`, `@abstract` and `@keywords` follow the title and precede the body. `@ref key text` defines a bibliography entry; that line grammar lives in [`bibliography.mjs`](../packages/bibliography.mjs). `--bib` appends BibTeX records as `@ref` lines and requires article mode. Missing citations and duplicate keys fail the build.

`@article zh-CN` selects Chinese labels, captions and joining rules. `@page width height margin columns size` records a layout profile. Duplicate dimensions fail.

## 7. Package commands

Registered package and command names match `^[a-z][a-z0-9-]{0,47}$`. A qualified name is `package.command`. academic and algorithms load without `@import`. Other shipped packages load after `@import`. An unaliased import exposes unique short names. An alias exposes qualified names only. Duplicate imports and namespace collisions fail.

```md
@import chemistry as chem
@chem.reaction 2H2 + O2 -> 2H2O
```

The host classifies one invocation:

| Form | Boundary |
|---|---|
| `line` | `@command` arguments become `title`. `body` is empty. |
| `indent` | The next non-empty line is indented by two spaces or one tab. One indent level is stripped. Blank lines inside are kept. Dedenting ends the body. |
| `fence` | `:::command` opens the body. A `:::` with the same indent closes it. A deeper closer is literal. Nesting is rejected. |
| `document` | `@document command` after imports consumes the remaining file. The command must declare `document: true`. |

`@set command key=value ...` configures `label`, `counter`, `scope` and `style` before commands run. Duplicate keys fail. A command may take `#id` before its title. Anchors must be unique and need a label or title.

Reserved host names are `article`, `page`, `ref`, `author`, `affiliation`, `abstract`, `keywords`, `set`, `import` and `document`.

## 8. JavaScript packages

`--package file.mjs` registers the module under the file stem. The document must `@import` that name before the module runs. The default export is a command table. Each command supplies `parse(input, node)` and may set `label`, `counter`, `scope`, `style` and `document`. The host grammar only recognizes the invocation boundary. The package parser owns the body language.

Always-on syntax modules are not command tables. [`citations.mjs`](../packages/citations.mjs) owns `@cite-style` and `[@key]`. [`refs.mjs`](../packages/refs.mjs) owns `[#id]`. [`bibliography.mjs`](../packages/bibliography.mjs) owns `@ref` and BibTeX.

`input` is frozen and contains `locale`, `form`, `title`, `body`, `anchor`, `number`, `reference`, `config`, `line` and `readTable`. `parse` returns a non-empty array of nodes, synchronously.

| Constructor | Result |
|---|---|
| `node.text(text, indent?)` | Paragraph |
| `node.emphasis(text, indent?)` | Emphasized paragraph |
| `node.heading(text)` | Heading line |
| `node.step(text, indent?)` | Numbered step |
| `node.equation(tex)` | Display formula |
| `node.aligned(left, right, meta)` | Aligned equation row |
| `node.code(text)` | Literal listing line |
| `node.row(cells, header?, grid?)` | Table row, 2–16 cells, no `\|` |
| `node.drawing(width, height, primitives)` | Vector drawing |
| `node.image(path, caption, options?)` | Figure |
| `node.panel(path, caption, options)` | Panel inside a figure group |

A package may `export const styles` as a map of synchronous callbacks. A stylesheet names a callback with `typiset-js: name`. The callback receives `tag`, `attrs`, `index`, `ordinal` and `text` and returns a property object. Document strings live in [translation packages](../packages/locales/). A package may `import {heading, t} from 'typiset:/packages/i18n.mjs'`. Shared numeric, unit, tick, table-span, statistics and bibliography kernels run in C++ and are also exported from `typiset:native`.

```js
export default {
  note: {
    document: true,
    parse({form, title, body}, node) {
      const text = form === 'line' ? title : body;
      return text.trim().split(/\r?\n/).filter(s => s.trim()).map(s => node.text(s.trim()));
    }
  }
};
```

`--script build.js` is a classic script. It sees the global string `markdown` and must evaluate to a Markdown string. It may call `typiset.math`, `typiset.style`, `typiset.configure` and `typiset.package`. Load only trusted scripts and packages. See the [custom parser example](../examples/domains.md) and [stats.mjs](../examples/stats.mjs).

### Third-party translations

Register the file with `typiset build paper.md paper.typs --package korean.mjs`. Import it at the start of the document. A translation-only module needs no default export. Use a font that covers the target language.

```js
// korean.mjs
export const locales = {
  ko: {Theorem: '정리', Lemma: '보조정리', Proof: '증명', References: '참고문헌'}
};
```

```markdown
@import korean
@locale ko-KR
@theorem #bound
  A ≤ B.

See [#bound].
```

Packages can also import `registerLocale` from `typiset:/packages/i18n.mjs` and call `registerLocale('ko', {Figure: '그림'})`. See the [English catalog](../packages/locales/en.mjs) for keys. Values must be strings. Later registrations replace matching keys for this document only. Missing keys fall back from region to base language to English. Articles can use `@article ko-KR`. Packs extend script strings. Layout uses the existing base language ID or the English ID for unsupported languages.

Built-in and third-party modules export `locales` and optionally `localeOptions`. The compiler registers the [bundled modules](../packages/locales/index.mjs) first, then third-party modules in document import order. This example inherits German translations and formatting, replaces one term and the date format, and adds the alias `austrian`.

```js
// regional.mjs
export const locales = {'de-AT': {Lemma: 'Hilfssatz'}};
export const localeOptions = {
  'de-AT': {
    aliases: ['austrian'],
    formatDate: (year, month, day) => day + '.' + month + '.' + year
  }
};
```

Optional rules include `heading`, `academicHeading`, `stepReference`, `joinList`, `pluralize`, `formatDate`, `pageWord`, `pageReference` and the `abbreviations` map. See [formatting functions](../packages/format.mjs) for callback arguments. Pass the same options as the third argument to `registerLocale` for dynamic registration.

## 9. Shipped commands

| Package | Commands | Import |
|---|---|---|
| academic | `theorem`, `lemma`, `proposition`, `corollary`, `definition`, `example`, `assumption`, `proof`, `remark` | default |
| algorithms | `algorithm` | default |
| align | `align` | `@import align` |
| tables | `table` | `@import tables` |
| figures | `figure`, `panels` | `@import figures` |
| listings | `code` | `@import listings` |
| charts | `bars`, `line` | `@import charts` |
| flow | `flow` | `@import flow` |
| circuit | `circuit` | `@import circuit` |
| sequence | `sequence`, `timing` | `@import sequence` |
| gantt | `gantt` | `@import gantt` |
| plot | `plot` | `@import plot` |
| units | `measure`, `convert` | `@import units` |
| chemistry | `reaction` | `@import chemistry` |
| statistics | `summary` | `@import statistics` |

Each package defines its own body language. The host grammar does not interpret those lines. Worked manuscripts are listed in [examples](../examples/README.md).

## 10. What the reader sees

After expansion, the compiler writes a `.typs` document. Scripts, package source and selectors stay on the build side. The reader lays out blocks, formulas, images and recorded styles. A new package can add authoring syntax without changing the reader, provided it emits the node types above.
