<div align="center">
  <img src="assets/readme/banner.png" alt="Tyπ" width="100%">
  <p><strong>一份研究论文源稿，生成精确的印刷版面，也适应更小的阅读屏幕。</strong></p>
  <p><a href="README.md">English</a> · <a href="docs/README.zh-CN.md">文档</a> · <a href="examples/README.zh-CN.md">示例</a> · <a href="docs/ROADMAP.md">路线图</a></p>
</div>

## TyPiSet 是什么？

TyPiSet 是用 C++20 编写的研究文档编译器和排版引擎。它把语义化 Markdown 源稿编译为可携带的 `.typs` 文件，再按指定页面尺寸排版并导出 PDF。作者只写一份论文；出版方可以采用固定的双栏印刷版式，读者也能从同一个已编译文档生成较窄的阅读版式。

## 为什么还需要新的排版系统？

固定版面的 PDF 很适合印刷，但在小屏幕上缩放整页会让文字、公式和图注都变小。TyPiSet 将阅读顺序、文档结构和引用与页面坐标分开保存，使同一份内容能够针对不同尺寸重新排版。期刊需要稳定版面时，仍可使用精确匹配的页面配置。

编译器与阅读端分离：编译器处理语法、样式、图片、公式和字体；独立阅读端无需作者的构建脚本或本地源字体，就能排版并导出已编译文档。目前项目是 **0.1.0 原型**，输出后端为 PDF，`.typs` 二进制格式仍在实验阶段。

## 主要特色

- **一份源稿，多种尺寸。** 可以匹配精确的出版版式，也可以重排为窄屏单栏页面。
- **学术文档结构。** 论文、章节、公式、插图、表格、代码、引用、参考文献和交叉引用均有对应的文档元素。
- **可携带的排版资源。** 字体子集、OpenType 塑形、双向文字处理与矢量公式随编译结果一起保存。
- **可编程样式。** 支持用 Sass 和类 CSS 属性定义页面与元素样式，也可用可选的 QuickJS 构建脚本预处理源稿。
- **增量构建。** `typiset build ... --watch` 可在直接输入文件变化后重建，并复用符合条件的文本与排版计算。

## 编写源稿和样式

TyPiSet Markdown 描述论文内容，不在源稿中固定页面尺寸。交叉引用使用稳定标识符，重新排版后仍能指向正确的对象：

```md
@article

# A Sample Paper
@author Ada Example
@abstract A short summary of the paper.

## Method

@figure #pipeline The processing pipeline
  profile.png | width=90% | caption=bottom

See [#pipeline] for the workflow.
```

样式表控制字体和元素外观；需要期刊指定版式时，也可以另加页面配置。内容源稿本身与输出平面无关：

```scss
h2 { font-size: 12pt; }
section > p {
  line-height: 1.2;
  text-indent: 10pt;
}
figure { margin-top: 8pt; margin-bottom: 8pt; }
```

导出时通过 `--target` 指定页面尺寸。精确配置可保留期刊版式，其他尺寸则使用阅读端的回退版式，将同一份编译内容重新排版。

TyPiSet 实现的是 Markdown、Sass 和类 CSS 排版属性中已明确支持的子集。完整用法见[写作参考](docs/MARKDOWN.zh-CN.md)、[样式示例](examples/README.zh-CN.md)和[会议论文模板](examples/CONFERENCE.zh-CN.md)。

## 完整论文示例

[TyPiSet 系统介绍论文](examples/readme-paper.md)说明编译器、排版引擎、字体处理和 PDF 工作流程。这是一篇 **5 页的 A4 双栏论文**，包含公式、插图、表格、代码、文献引用和交叉引用。[查看完整 PDF](assets/readme/english-paper-a4.pdf)。

<div align="center">
  <img src="assets/readme/english-paper-a4-page-1.png" alt="TyPiSet 系统介绍论文第 1 页" width="220">
  <img src="assets/readme/english-paper-a4-page-2.png" alt="TyPiSet 系统介绍论文第 2 页" width="220">
  <img src="assets/readme/english-paper-a4-page-3.png" alt="TyPiSet 系统介绍论文第 3 页" width="220">
  <img src="assets/readme/english-paper-a4-page-4.png" alt="TyPiSet 系统介绍论文第 4 页" width="220">
  <img src="assets/readme/english-paper-a4-page-5.png" alt="TyPiSet 系统介绍论文第 5 页" width="220">
</div>

## 二进制包

正式版本发布后，可从 [GitHub Releases](https://github.com/sunxfancy/TyPiSet/releases) 下载对应系统和处理器架构的压缩包。对照 `SHA256SUMS` 校验后完整解压，按[快速入门](docs/QUICKSTART.md)运行。PR 和主分支的 Actions 也会生成临时测试包。系统要求和标签发布步骤见[发布指南](docs/RELEASE.md)。

## 构建与使用

需要 CMake 3.28+ 和 C++20 工具链。首次配置会下载已锁定版本的依赖。在仓库根目录执行：

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
./build/typiset build examples/readme-paper.md paper.typs --style examples/readme-paper.scss
./build/typiset export paper.typs print.pdf --target 595x842 --format pdf
./build/typiset export paper.typs reading.pdf --target 280x540 --format pdf
```

Windows Visual Studio 构建请将 `./build/typiset` 换成 `build\\Release\\typiset.exe`。更多选项见[模块与构建指南](cmake/README.zh-CN.md)。

### 创建项目

单栏文章可选 `article`，带例题和练习的分章教材可选 `textbook`，会议论文草稿可选 `acm` 或 `ieee`。请指定新目录，已有目录不会被覆盖。

```sh
./build/typiset init --list
./build/typiset init article my-article
./build/typiset preview my-article
```

预览项目目录时，程序自动读取 `paper.md` 和 `paper.scss`，也可以用 `--style` 指定其他样式。项目中的 README 包含构建和导出 A4、手机版 PDF 的命令。会议论文项目另附审稿脚本。

### 实时预览

运行 `./build/typiset preview examples/readme-paper.md --style examples/readme-paper.scss`，在新版 Chrome、Edge 或 Firefox 中打开终端打印的本机地址。点击 **Download PDF** 保存当前结果，按 Ctrl+C 停止服务。请只在可信计算机上预览可信项目，本机其他用户也可以访问预览。

默认采用 A4（595×842 点）。可以加 `--target 280x540` 查看手机版，或加 `--port 8080` 指定端口。页面打开时每 250 毫秒检查一次源稿和命令行显式指定的输入文件。仅加载视口附近的页面。保存时复用内容未变的页面，原页移动后跟随该页。原页内容改变时按原页码和页内相对位置恢复，页数缩短时最多回到末页。编译失败时显示错误并保留上一版。修改图片、导入的样式等间接依赖后需要重启预览。

点击预览中的段落，在只读 **Source** 栏定位 Markdown。点击源稿中的段落首行，或输入行号并点击 **Locate**，可跳回排版页面。定位精度为内容块首行，折行后仍指向同一行。自动生成的内容和部分复合对象没有映射。编译失败时，源稿和预览同时保留上一次成功的版本，错误栏显示本次失败的原因，以及可用的文件名、行列和修复提示。本机其他用户也可以通过预览服务读取源稿。

构建会将离线 PDF.js 渲染器放在可执行文件旁的 `pdfjs/` 目录，移动程序时请一并复制。服务端仍会生成完整 PDF 和单页 PDF。预览画布用于阅读，选择文字和打开文内链接请下载完整 PDF。

## 开发者说明

[编译器](src/compiler.cpp)解析源稿并生成 `.typs`；[排版引擎](src/layout.cpp)选择页面配置并放置内容；[PDF 后端](src/pdf.cpp)写出结果。可从[公开 C++ 接口](include/typiset/typiset.hpp)、[模块与架构指南](cmake/README.zh-CN.md)和[示例](examples/README.zh-CN.md)入手。构建后运行 `ctest --test-dir build -C Release --output-on-failure`。[CI](.github/workflows/ci.yml)覆盖 Windows、macOS 和 Linux。

项目代码及文档采用 [MPL-2.0](LICENSE)，自有[示例及模板](examples/LICENSE)采用 MIT。另见[品牌政策](TRADEMARKS.zh-CN.md)与[第三方声明](THIRD_PARTY_NOTICES.zh-CN.md)。

[C++ API](docs/IR.zh-CN.md) · [模块职责](docs/MODULES.zh-CN.md)
