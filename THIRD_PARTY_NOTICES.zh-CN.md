# 第三方许可声明

[English](THIRD_PARTY_NOTICES.md)

第三方测试文档的来源和许可见[真实文档说明](tests/corpus/README.md)。

第三方代码和字体保留各自的许可。下表列出 [CMake](CMakeLists.txt) 和[依赖配置](cmake/Dependencies.cmake)中固定版本对应的上游声明文件。分发二进制时请保留适用的上游声明，包括嵌入字体的声明。还需核对单独文件的声明及 ICU 等可选系统库的许可。ZeroErr 用于测试。此清单不替代上游许可原文。

| 组件 | 许可 | 上游声明文件 |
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

CMake 将声明原文汇集在构建目录的 `licenses/` 下。分发二进制时，请附上适用的声明，并向接收者说明如何取得该构建版本对应的 MPL 源码。
