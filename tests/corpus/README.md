# 真实文档来源与再分发说明

这里存放 11 份测试输入。原作者保留各自的权利。仓库代码许可证不覆盖这些文档。运行 [回归测试](../../papers/README.md#真实文档回归集) 时只读取本地文件，转换稿与导出文件写到临时目录。[SHA256SUMS](SHA256SUMS) 固定输入版本，文本按 LF 校验。

## 英文论文

三份原始 PDF 来自 [JOSS 出版仓库](https://github.com/openjournals/joss-papers)，文件路径为 `joss.0NNNN/10.21105.joss.0NNNN.pdf`。作者按 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 授权，原件保留署名、来源和图注。第三方素材以文中标注为准。

| 文件 | 作者 | 原文 |
| --- | --- | --- |
| [3009.pdf](3009.pdf) | Jacques Serizay、Julie Ahringer | [Generating fragment density plots in R/Bioconductor with VplotR](https://doi.org/10.21105/joss.03009) |
| [3020.pdf](3020.pdf) | Prashant K. Jha、Patrick Diehl | [NLMech: Implementation of finite difference/meshfree discretization of nonlocal fracture models](https://doi.org/10.21105/joss.03020) |
| [3022.pdf](3022.pdf) | Giulio Fabbian、Julien Peloton | [Simulating instrumental systematics of Cosmic Microwave Background experiments with s4cmb](https://doi.org/10.21105/joss.03022) |

测试逐页抽取文字和九幅图，去掉重复刊头图，转义排版特殊字符，添加双栏、顶部浮动、图注和每篇一组作者年份引用链接。NLMech 第二幅图按原页区域裁出以保留矢量部分。PDF 抽取可能改变断词、公式和阅读顺序，转换稿只用于回归。

## 数学与长书

以下作品在美国为公版。其他司法辖区请核对当地保护期。两份 PDF 未修改，保留原电子书内的 Project Gutenberg 许可及制作人员说明。

- Leonard Eugene Dickson，[First Course in the Theory of Equations](https://www.gutenberg.org/files/29785/29785-pdf.pdf)，[原件](29785.pdf)。[原生用例](29785.md)改写自第一章关于本原单位根的定理和证明。
- G. H. Hardy，[A Course of Pure Mathematics](https://www.gutenberg.org/files/38769/38769-pdf.pdf)，[原件](38769.pdf)。[原生用例](38769.md)改写自第一章关于聚点的 Weierstrass 定理和证明。
- Jane Austen，[Pride and Prejudice](https://www.gutenberg.org/cache/epub/1342/pg1342.txt)，[英文全文](austen.txt)。取起止标记之间的纯文本，合并段内空白，保留序言和插图说明。测试修改临时副本第 30 章标题，比较 watch 与干净构建的二进制输出。320×480 下抽页计时仅作记录。Linux 上子进程峰值 RSS 上限初设为 1 GiB，按单个子进程最大值计算。

### 整书原生重排

| 原书 | 可编辑稿 | 正文 | 独立公式 | 定理、引理、推论和命题 | 插图 |
| --- | --- | --- | ---: | ---: | ---: |
| [Dickson 原始 TeX](https://www.gutenberg.org/files/29785/29785-t.zip) | [29785-full.md](29785-full.md) | 序言、十章、附录、答案和索引 | 639 | 66 | 26 |
| [Hardy 原始 TeX](https://www.gutenberg.org/files/38769/38769-t.zip) | [38769-full.md](38769-full.md) | 三篇序言、十章和四篇附录 | 2097 | 122 | 75 |

两份 Markdown 是从上游 TeX 转换的回归稿。标题与作者写入文章元数据，目录由标题生成。略去出版广告、空白页、站点许可页等前后附页。将自定义数学命令转换为引擎支持的 TeX，Hardy 采用上游现代化记号分支。原版对齐、分栏习题和表格间距作了调整，脚注随文排入。正文保留原书中的页码引用，不能按新版页码查找。原始 PDF 供校对，未对每个公式的数学等价性逐项人工审校。
两书保留原编号，Dickson 的 115 个小节和 Hardy 的 195 个具名小节使用三级标题，在 PDF 中生成章下书签。Hardy 只有编号而没有标题的段落仍随正文排版。

两书的 101 幅插图沿用原稿的图号。Dickson 按 eepic 中的标号排印，Hardy 按 TeX 图注排印，包括 15a–15d、18a–18c、41a–41c 和附录 A–D。图号与原书正文引用对应。居中排印的图注和插图保持在同一页。

Dickson 的 151 处和 Hardy 的 145 处独立公式编号改用 `\tag{数字}`，保留撇号。数字标签默认靠右，可用 `\leqno` 改为靠左。公式占满栏宽时，标签移到下一行并与公式保持同页。多行推导内部的行号保留在原来的数学表达式中。

`real_textbooks` 逐页检查孤立编号、单独留在页底的公式引导词、图号顺序和公式标签。断词统计依赖本项目 PDF 导出的软连字符替代文本，`fragment_tails` 记录断词后只剩一至四个小写字母的行，`consecutive_hyphens` 记录连续三行或以上的断词序列。版面填充率方差按正文底部墨迹位置计算，包含章末短页。

Dickson 的综合除法表按运算步骤拆成小矩阵，保留了相邻步骤共享的中间行。导数展开和 Hardy 的消元推导将说明文字移回正文，分别排出前后的公式。测试要求两种尺寸都不出现低于 80% 缩放的独立公式警告。

只有独立插图使用 PNG。Dickson 的图由源码包中 images 下的 eepic 文件通过 TikZ 独立渲染，证明中的三幅尺规作图移至证明之前。Hardy 的图取自源码包内独立的 PDF 插图。字体、正文和公式由 TyPiSet 排版。无需网络或本地 LaTeX 环境即可运行。插图用 `@figure` 指定宽度和 `crop=auto`。自动裁边仅去掉纯白像素，墨迹外最多保留一像素白边，全白图保持原尺寸。测试检查每本书的首图确实裁掉了白边。

每本书有三段显式标注的证明。Dickson 沿用原稿 Proof 环境，Hardy 标记有理数根式、聚点和极限加法三处论证。其他叙述式证明保留为正文。原书章节引用和定理名称可以与引擎生成的编号不同。

```sh
ctest --test-dir build -R '^real_textbooks$' -V
```

测试从同一份源稿构建 390×540 与 595×842 两个分页索引，再分别导出全文。检查十章顺序、索引页数与页脚、独立公式的 PDF ActualText 和绘制路径边界、语句类型顺序与编号唯一性、图数、证明与证毕标志配对。窄版必须出现跨页证明，另对起止页分别单页导出并逐像素比对。原有短用例仍检查两种宽度下的定理回链。两本书的公式预算分别为 64 MiB 和 128 MiB。

## 软件手册

The Go Authors，Go 1.17 的 [语言规范](https://github.com/golang/go/blob/go1.17/doc/go_spec.html)及[汇编指南](https://github.com/golang/go/blob/go1.17/doc/asm.html)。[go_spec.html](go_spec.html) 和 [asm.html](asm.html) 保留上游 HTML 源码，见 [BSD 三条款许可](LICENSE)。转换时将标题展开为同级目录，代码块按四空格展开制表符，分别保留到 Rune literals 和 amd64 的章节链接供检查。

## 多语言文档

Creative Commons 的三份许可摘要正文按[网站政策](https://creativecommons.org/policies/#license)以 [CC0](https://creativecommons.org/publicdomain/zero/1.0/) 发布。摘要所介绍的许可与摘要文字本身的授权不同。测试文本不是法律条款，也不代表官方排版。

- [阿拉伯语](ar.txt) · [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/deed.ar)
- [波斯语](fa.txt) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.fa)
- [印地语](hi.txt) · [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/deed.hi)

保留网页 main 元素的全部正文和脚注，移除语言选择器、脚本、样式和 SVG，合并段内空白。检查提取文本时忽略空白和页码，另从绘制坐标验证双向标题中的数字顺序。
