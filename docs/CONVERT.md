# Conversion tests

[简体中文](CONVERT.zh-CN.md) · [Documentation](README.md) · [IR](IR.md) · [Cascade](CASCADE.md)

Conversion fixtures live in [`tests/convert`](../tests/convert). Each file holds many pairs. A line that is exactly `<<<` starts the input. A line that is exactly `>>>` starts the expected output. The next `<<<` starts another case.

~~~text
# optional comment
<<<
# Title
Hello.
>>>
<document>
  <h1>Title</h1>
  <p>Hello.</p>
</document>
~~~

The file stem selects the conversion. `xml` dumps the element tree from `compile_ir()`, then the reading-order flow used by tables and display equations. `sass` and `scss` expand a stylesheet with `compile_css()`. `style` parses profiles and remaining CSS. `pdf` compiles, lays out and writes a stable page snapshot after checking that the PDF header is present and the bytes are deterministic.

Optional header lines before the first `<<<` set `target`, `style`, `css`, `script`, `root`, `syntax` or `module`. `module` copies one or more stylesheet files beside the temporary Sass input so `@use` can resolve them. An expected block that starts with `! ` requires the conversion to fail with that diagnostic.

`typiset_tests` runs every `tests/convert/*.txt` file. Set `TYPISET_UPDATE_CONVERT=1` to rewrite the expected blocks from the current compiler.

~~~sh
TYPISET_UPDATE_CONVERT=1 ./build/typiset_tests
~~~
