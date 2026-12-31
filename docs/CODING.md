# TyPiSet C++20 tooling

[简体中文](CODING.zh-CN.md) · [Build guide](../cmake/README.md) · [C++ module map in Chinese](MODULES.zh-CN.md)

Apply these rules to project C++ in `include/`, `src/`, `tests/` and `examples/`. Leave vendored code, generated files and test baselines alone. Separate formatting from behavior changes.

## Formatting and naming

- [clang-format](../.clang-format) uses four spaces, 100 columns, LF and attached braces. Leave a blank line between definitions. Bind pointers and references to the type, as in `const Document& document`. Preserve include order because some internal headers depend on their inclusion context.
- Use `PascalCase` for types and `snake_case` for namespaces, functions, parameters and local variables. Declare one variable per statement. Brace conditional and loop bodies. Preserve existing public names when applying style fixes.
- [clang-tidy](../.clang-tidy) checks dangling handles, use after move, narrowing, unnecessary copies and readability. Review control flow and value ranges before changing code. Linux CI treats project warnings as errors.
- [Internal naming rules](../src/.clang-tidy) use `snake_case` for members and enumerators, a trailing `_` for private members and `kPascalCase` for global and static constants. Keep public API spelling stable.
- Share [document limits](../src/document_limits.hpp) across compilation, storage and indexing. Split long functions by responsibility, for example by separating line break selection from glyph and link generation.

## Compilation database

[clangd](../.clangd) reads CMake's C++20 flags, dependency directories and generated include paths from `build-clang/compile_commands.json`. Choose the command for your platform and keep your usual build tree. Reconfigure after adding sources or changing build options.

```sh
# Windows x64 Developer PowerShell
cmake -S . -B build-clang -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl

# Linux / macOS
cmake -S . -B build-clang -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
```

## Check one file

```sh
clang-format --dry-run --Werror src/shaping.cpp
clang-format -i src/shaping.cpp
clang-tidy --verify-config
clang-tidy -p build-clang src/shaping.cpp
```

Use clang-format 20.1.8 for consistent output. Only the second command edits files. clangd runs fast checks while editing. Run clang-tidy on affected translation units before committing. Check internal headers through their owning .cpp files.

## Project checks

Use a full build with the compiler and tests enabled. Build first to generate headers. The checker reports any tracked project source missing from the compilation database.

```sh
python tools/check_cpp.py --format-only
python tools/check_cpp.py --build build-clang --jobs 4
```

All compatibility probes are compiled and analyzed. CTest runs `coverage_layout` by default. Four probes retain historical output expectations. Reconfigure with `-DTYPISET_LEGACY_COVERAGE=ON` and run `ctest --test-dir build-clang -R "^coverage_" --output-on-failure` to run all five.

## Layout engine boundaries

| Change | Entry points | Invariant |
| --- | --- | --- |
| Style and language | [Properties](../src/style_properties.hpp), [validation](../src/format.cpp), [localization](../src/localization.cpp) | Preserve serialized IDs. Define ranges for new properties and test round trips. |
| Paragraphs and glyphs | [Paragraphs](../src/paragraph.cpp), [Unicode wrapping](../src/unicode_wrap.cpp), [shaping](../src/shaping.cpp) | Share spacing defaults and pass shaping options per call. Keep source offsets in UTF-8 bytes for links and style spans. |
| Blocks and tables | [Block layout](../src/block_layout.cpp), [grids](../src/grid.cpp) | Produce boxes at the given width. Use [article composition](../src/typeset.cpp) for coordination across blocks. |
| Pages | [Pagination](../src/pagination.cpp), [decoration](../src/page_decoration.cpp) | Apply space constraints before pagination. Position running heads, folios and margin notes afterwards. |
| Incremental layout | [Layout objects](../src/layout_object.cpp), [article sessions](../src/article_session.cpp), [measurements](../src/measurements.cpp) | Layout objects own region checkpoints. Sessions handle edits. Compare incremental output with a fresh layout when changing cache behavior. |

Keep related logic together. Separate files when callers, reuse or build dependencies justify it. Declare shared interfaces in internal headers. Keep public spelling stable. Use trailing underscores for private fields, snake_case for enumerators and `kPascalCase` for constants.

Configure CMake with `-DTYPISET_WARNINGS=ON` for extra diagnostics on project targets. CI runs clang-format 20.1.8 and checks every project translation unit with clang-tidy 20.1.0. When generating an analysis database with GCC, use `-DCMAKE_CXX_SCAN_FOR_MODULES=OFF` to keep GCC-specific module options out of Clang invocations.

## Compilation, export and verification

- [Compilation](../src/compiler.cpp) normalizes source and orders the stages. After math isolation, [link lowering](../src/lower_links.cpp) resolves footnotes before computing final byte offsets. Keep QuickJS types in script adapters.
- [Bibliography parsing](../src/bibliography.cpp) produces records. Change entry text in [formatting](../src/bibliography_format.cpp) and in-text references or groups in [citations](../src/citation.cpp).
- [Composite layout](../src/composite_layout.cpp) returns the first unconsumed block index. Article composition applies the trailing break policy of the whole group.
- [PDF export](../src/pdf.cpp) owns object numbering, destinations and cross-reference offsets. [Document processing](../src/pdf_document.cpp) handles labels and forms. [Page content](../src/pdf_content.cpp) emits painting instructions and reports resource use. Verify forward links whenever adding objects.

Run these checks in a Release build with testing enabled. Multi-configuration generators usually place binaries under a Release subdirectory.

```sh
ctest --test-dir build -C Release -R architecture --output-on-failure
cmake --build build --config Release --target typiset_layout_benchmark
./build/typiset_layout_benchmark 1000 7
```

The [architecture check](../tests/check_architecture.py) follows literal includes from CMake target sources and public headers to detect cycles and forbidden dependencies. Macro expansion, generated header internals and linked symbols are outside its scope.

The [benchmark](../tests/layout_benchmark.cpp) takes a paragraph count and an odd sample count. Each sample edits a middle paragraph and compares incremental and fresh PDF bytes. Times are per-stage medians. Edit timing covers reflow alone. Peak RSS on Linux and macOS covers the whole process. Alternate versions on an idle machine with identical inputs and build settings. CI checks correctness without timing thresholds.
