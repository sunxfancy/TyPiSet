# TyPiSet C++20 tooling

[简体中文](CODING.zh-CN.md) · [Build guide](../cmake/README.md)

Apply these rules to project C++ in `include/`, `src/` and `tests/`. Leave vendored code, generated files and test baselines alone. Migrate existing modules incrementally and separate formatting from behavior changes.

## Formatting and naming

- [clang-format](../.clang-format) uses four spaces, 100 columns, LF and attached braces. Leave a blank line between definitions. Bind pointers and references to the type, as in `const Document& document`. Preserve include order because some internal headers depend on their inclusion context.
- Use `PascalCase` for types and `snake_case` for namespaces, functions, parameters and local variables. Declare one variable per statement. Brace conditional and loop bodies. Preserve existing public names when applying style fixes.
- [clang-tidy](../.clang-tidy) checks dangling handles, use after move, narrowing, unnecessary copies and readability. Review control flow and value ranges before changing code. Existing warnings are advisory during migration.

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

## Layout engine boundaries

| Change | Entry points | Invariant |
| --- | --- | --- |
| Style and language | [Properties](../src/style_properties.hpp), [validation](../src/format.cpp), [localization](../src/localization.cpp) | Preserve serialized IDs. Define ranges for new properties and test round trips. |
| Paragraphs and glyphs | [Paragraphs](../src/paragraph.cpp), [Unicode wrapping](../src/unicode_wrap.cpp), [shaping](../src/shaping.cpp) | Share spacing defaults and pass shaping options per call. Keep source offsets in UTF-8 bytes for links and style spans. |
| Blocks and tables | [Block layout](../src/block_layout.cpp), [grids](../src/grid.cpp) | Produce boxes at the given width. Use [article composition](../src/typeset.cpp) for coordination across blocks. |
| Pages | [Pagination](../src/pagination.cpp), [decoration](../src/page_decoration.cpp) | Apply space constraints before pagination. Position running heads, folios and margin notes afterwards. |
| Incremental layout | [Layout objects](../src/layout_object.cpp), [article sessions](../src/article_session.cpp), [measurements](../src/measurements.cpp) | Layout objects own region checkpoints. Sessions handle edits. Compare incremental output with a fresh layout when changing cache behavior. |

Compile new implementations separately and declare shared interfaces in internal headers. Keep public spelling stable. Use trailing underscores for private fields, snake_case for enumerators and `kPascalCase` for constants.

Configure CMake with `-DTYPISET_WARNINGS=ON` for extra diagnostics on project targets. CI runs clang-format 20.1.8 and checks selected layout modules with clang-tidy 20.1.0. When generating an analysis database with GCC, use `-DCMAKE_CXX_SCAN_FOR_MODULES=OFF` to keep GCC-specific module options out of Clang invocations.
