# Maintaining the build

[简体中文](README.zh-CN.md) · [Build commands](../README.md)

Start with [CMakeLists.txt](../CMakeLists.txt). The CLI links to the compiler, which exposes the layout engine. With `-DTYPISET_READER_ONLY=ON`, the CLI links directly to the engine and skips the compiler and tests. Use `-DBUILD_TESTING=OFF` for a full compiler without ZeroErr or tests.

| Change | Edit |
|---|---|
| Add a C++ source or change target visibility | [CMakeLists.txt](../CMakeLists.txt) |
| Update a dependency URL, hash or platform workaround | [Dependencies.cmake](Dependencies.cmake) |
| Build vendored MicroTeX and LibSass as C++17 libraries | [Native.cmake](Native.cmake) |
| Register an ES module package or embed a math font | [Resources.cmake](Resources.cmake) |
| Add a pipeline or document test | [Tests.cmake](Tests.cmake) |

Keep shared dependencies above the reader-only return. Put compiler dependencies below it and test dependencies inside the testing guard. Each `.mjs` module is embedded separately and loaded by name. Edit the inputs instead of generated headers.

## Document tests

```cmake
typiset_test_document(methods 280x540 --style "${sample}/methods.scss")
```

This registers a compilation fixture and exports at 595×842 and 280×540. Arguments after the narrow target pass through to the build CLI. CTest writes to the build root for compatibility with CI. If `tests/golden/<stem>.txt` exists and Python 3 is available, CTest also extracts that PDF with [tests/pdf_extract.py](../tests/pdf_extract.py) and compares the text. Update [the example runner](../examples/render.cmake) separately for public examples.

Conversion fixtures in [`tests/convert`](../tests/convert) use `<<<` for input and `>>>` for expected output. Extra `<<<` blocks supply stylesheets. These fixtures must not read `examples/`. See [conversion tests](../docs/CONVERT.md). Rewrite those expected blocks with `TYPISET_UPDATE_CONVERT=1`.

Use [the font download script](../tests/fonts.cmake) for optional suites. `TYPISET_TEST_FONT` takes a file. `TYPISET_CFF_FONTS` and `TYPISET_SCRIPT_FONTS` take directories. Configure resolves those paths before CTest runs.

Missing PyMuPDF, pikepdf or pypdfium2 skips the matching Python checks. Pass `-DTYPISET_REQUIRE_PYTHON_TESTS=ON` to fail instead, and `-DPython3_EXECUTABLE=` to select the interpreter that owns those packages. `-DTYPISET_REQUIRE_PINYIN=ON` fails configuration when ICU transliteration is unavailable. CI uses both requirements on Windows, macOS and Linux.
