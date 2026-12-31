# XML + CSS + Condition

[简体中文](CASCADE.zh-CN.md) · [Document contract](FORMAT.md)

XML describes content and hierarchy. CSS describes declarations and precedence. Condition determines when a rule applies. The fragments below are logical views of one example.

~~~xml
<document>
  <section id="intro">
    <h2>Introduction</h2>
    <p>First paragraph.</p>
    <p>Second paragraph.</p>
  </section>
</document>
~~~

~~~scss
$limit: 360pt;
section { color: navy; }
p { font-size: 12pt; }
@media (max-width: $limit) {
  #intro > p:nth-of-type(2) { font-size: 10pt; color: red; }
}
~~~

## Build

1. Build one ordered element tree from Markdown sections, headings, paragraphs and explicit tags. Validate tag balance, attributes, identifiers and references. Code, formulas and literal package output have independent parsing boundaries. Report structural errors before invoking style hooks.
2. Sass expands variables, nesting and mixins. Match each selector in a list independently. Child combinators inspect only the immediate parent. Adjacent `+` and general `~` siblings follow source order. `:not()` accepts one compound selector. Attribute tests include `=`, `^=`, `$=` and `*=`. Positions count elements from one, with type positions restricted to siblings of the same name.
3. Sort matching declarations from low to high by importance, specificity (IDs, then classes, attributes and pseudo-classes, then elements) and source order. Keep declarations that can win at another size.
4. Start each child with inherited values, then apply its own declarations. Parent specificity never competes with child declarations. Size, face, color and first-line indent inherit. Left margin does not. Build hooks must produce data. Conditions cannot invoke scripts.

## Layout

Evaluate anew for every target. Conditions use integer page width and height in pt before margins or columns. Support width and height and their min- and max- forms. Media lengths accept `pt`, `pc`, `px`, `in`, `mm` and `cm`, then round to whole points. Bounds are inclusive. AND intersects conditions. Unconditional declarations always apply. Reject unknown conditions. The last enabled declaration for each property wins. Resolve before measuring, breaking lines or paginating. Keep the source document immutable.

Authors can write the usual CSS forms. `margin` and `padding` accept one to four values. `padding-*` adds to the corresponding margin when both are set. Lengths accept the same absolute units as `@page`, plus `em` and `rem`. `em` uses the cascaded font size, or 12 pt when the engine default applies. `rem` uses the document font size. `line-height` also accepts a percentage. `font-weight` accepts `normal`, `bold` and 100–900, with 600 and above treated as bold. `font-style: oblique` selects italic. `text-align` accepts `start` and `end`. `hyphens: none` matches `manual`. Legacy `page-break-*` maps onto `break-*`, and `always` matches `page`. Colors accept CSS named colors, `#rgb`, `#rgba`, `#rrggbb`, `#rrggbbaa` with opaque alpha, `rgb()`, `rgba()`, `hsl()` and `hsla()`. `background` may be a single color. `text-decoration: underline` draws a rule under each text line. `letter-spacing` and `word-spacing` accept a non-negative length and are stored in thousandths of a point. `font-family` selects serif, sans-serif or monospace. `white-space` accepts `normal`, `nowrap` and `pre`. `text-transform` rewrites ASCII letters at build time. `border` draws a rule around each line box. `:lang()` matches the document language or an element `lang` attribute. Inline elements may set `color` and `text-decoration`. Documents that use inline paint write TYPS v16 span records; older files stay readable.

| Target | First paragraph | Second paragraph |
|---|---|---|
| 361×600 | 12 pt navy | 12 pt navy |
| 360×600 | 12 pt navy | 10 pt red |
| 320×600 | 12 pt navy | 10 pt red |

## TYPS v14 physical representation

Build the [sample text](../examples/cascade.md) with its [stylesheet](../examples/cascade.scss). Repeat only export to change the size.

~~~sh
typiset build examples/cascade.md cascade.typs --style examples/cascade.scss
typiset export cascade.typs narrow.pdf --target 360x600 --format pdf
typiset export cascade.typs wide.pdf --target 361x600 --format pdf
~~~

XML is an ordered build-time element tree within [TyPiSet Markdown](MARKDOWN.md) and the [source grammar](PARSER.md). v14 persists layout blocks, base appearance and ordered conditional declarations. Original XML and selectors cannot be reconstructed. An unconditional assignment folds into the base and removes weaker candidates for its property. With no remaining conditions the writer uses the existing v1–v13 selection.

v14 extends each v13 block after first-line indent and before image or formula payloads. All fields below are little-endian unsigned 32-bit integers. The count is present even when zero.

~~~text
rule_count
repeat rule_count:
    min_width  max_width  min_height  max_height
    property   value_hi   value_lo
~~~

Bounds lie in 0–20000 and must be ordered. Limits are 256 rules per block and 262144 per document. Value is `value_hi × 65536 + value_lo` with maxima 255 and 65535 respectively. Reject unknown properties, invalid values and truncated records.

| ID | CSS | 值 / Value |
|---|---|---|
| 1 | font-size | 6–72 pt |
| 2 | font-weight / font-style | 1 normal, 2 bold, 3 italic |
| 3 | margin-left | 0–256 pt |
| 4 | color | 0x000000–0xffffff |
| 5 | text-indent | 0–100 pt |
| 40 | margin-right | 0–256 pt |
| 41–44 | padding-left / right / top / bottom | 0–256 pt |
| 45 | background-color | 0x000000–0xffffff |
| 46 | text-decoration | 0 none, 1 underline |
| 47 | letter-spacing | 0–20000 thousandths of a point |

IDs 6–39 keep the properties already implemented for leading, breaks, tables and bibliography. Weight and italic share one face slot and cannot be combined. Inline elements support only static face overrides. Paragraphs, listings, tables, figures, drawings and aligned formulas apply the box, paint and tracking properties above during layout and PDF export. Tables still reject unrelated conditional text styles. Build hooks return final static overrides. This extension adds no chunk indexing or incremental input.

## Paragraph spacing in paged output

TyPiSet bounds the top margin of a body paragraph with `min-margin-top` and `max-margin-top`, and its bottom margin with `min-margin-bottom` and `max-margin-bottom`. These extensions accept CSS lengths from 0 to 256 pt and support media queries.

~~~css
p {
  margin-top: 6pt;
  min-margin-top: 4pt;
  max-margin-top: 10pt;
  margin-bottom: 6pt;
  min-margin-bottom: 5pt;
  max-margin-bottom: 12pt;
}
@media (max-width: 360pt) {
  p { max-margin-top: 7pt; max-margin-bottom: 8pt; }
}
~~~

Adjacent bottom and top margins collapse by taking the larger minimum, preferred value and maximum independently. The example allows gaps of 5–12 pt, or 5–8 pt on narrow pages. Pagination fits at the minimum and shares spare space in proportion to each gap's range. Final pages and forced breaks retain preferred spacing when possible.

Each margin defaults to its natural value as the minimum and twice that value as the maximum. A smaller explicit maximum lowers the default minimum. An explicit minimum wins over a conflicting maximum.
