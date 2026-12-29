# MicroTeX in TyPiSet

[中文](README.zh-CN.md)

The source and font subset comes from [NanoMichael/MicroTeX, revision 0e3707f](https://github.com/NanoMichael/MicroTeX/tree/0e3707f6dafebb121d98b53c64364d16fefe481d). Archive SHA-256 is `9da82a0d05ff4edec080938570ac86e3024c8d461c2d739a5eb3b6259aa69c1a`.

Keep [LICENSE](LICENSE) and all font notices in `res/fonts`. The import contains core C++ sources and headers plus the original fonts. Platform, demo and upstream build files are omitted.

TyPiSet adds a root-box accessor, operator break metadata and a drawing callback for outline offsets. The Unix resource lookup frees the buffer allocated by asprintf. See [cmake/Native.cmake](../../cmake/Native.cmake) for the static target and embedded font generation. On upgrades, preserve these changes and run the display-math, old-document and reflow tests.

Imported text files use normalized whitespace. Font binaries are unchanged.
