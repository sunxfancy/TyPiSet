# Third-party notices

[简体中文](THIRD_PARTY_NOTICES.zh-CN.md)

See the [document corpus notices](tests/corpus/README.md) for third-party test documents.

Third-party code and fonts retain their original terms. This inventory identifies upstream notice files for the versions pinned in [CMake](CMakeLists.txt) and [dependencies](cmake/Dependencies.cmake). Preserve applicable upstream notices when shipping binaries, including embedded fonts. Check individual file notices and any optional system libraries such as ICU. ZeroErr is used for testing. This inventory does not replace the upstream terms.

| Component | Terms | Upstream notice |
|---|---|---|
| Noto Serif SC | SIL OFL 1.1 | [OFL.txt](third_party/notoserifsc/OFL.txt) |
| ICU (Linux, macOS) | Unicode | licenses/ICU.txt |
| US English hyphenation | Kuiken | [Notice](third_party/hyphen/en_us.hpp) |
| MicroTeX | MIT | [LICENSE](third_party/microtex/LICENSE) |
| MicroTeX fonts | [Knuth](third_party/microtex/res/fonts/licences/Knuth_License.txt), [dsrom](third_party/microtex/res/fonts/licences/License_for_dsrom.txt), [OFL](third_party/microtex/res/fonts/licences/OFL.txt) | third_party/microtex/res/fonts/licences |
| HarfBuzz / subset | Old MIT | COPYING |
| SheenBidi | Apache-2.0 | LICENSE |
| Zstandard | BSD-3-Clause option | LICENSE |
| PDF.js 4.10.38 | Apache-2.0 | [LICENSE](https://github.com/mozilla/pdf.js/blob/v4.10.38/LICENSE) |
| cpp-httplib | MIT | [LICENSE](https://github.com/yhirose/cpp-httplib/blob/v0.73.0/LICENSE) |
| QuickJS-NG | MIT | LICENSE |
| stb | MIT option | LICENSE |
| TinyXML-2 | Zlib | LICENSE.txt |
| LibSass | MIT | COPYING, LICENSE |
| ZeroErr | MIT | LICENSE |

CMake stages notice files under `licenses/` in the build directory. When distributing binaries, include the applicable notices and provide recipients with the location of the corresponding MPL source for that build.
