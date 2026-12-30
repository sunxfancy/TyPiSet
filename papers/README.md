# ACM 与 IEEE 原文对照稿

这两份稿件用来检查 TyPiSet 的会议论文语言能否承接真实投稿源，而不是用手写短例。

| 稿件 | 原文 | 原文版式 | TyPiSet 样式 |
| --- | --- | --- | --- |
| [acm-agentstop](acm-agentstop/paper.md) | Pham 等，*AgentStop*，arXiv:2605.15206，ACM CAIS '26 | `acmart` `sigconf`，Letter，20 页 | [acm.scss](acm-agentstop/acm.scss) |
| [ieee-vis30k](ieee-vis30k/paper.md) | Chen 等，*VIS30K*，arXiv:2101.01036，IEEE TVCG | `IEEEtran` `journal,compsoc`，Letter，12 页 | [ieee.scss](ieee-vis30k/ieee.scss) |

两篇原文都在 arXiv 以 CC BY 4.0 发布。转换稿保留作者、正文、图表和参考文献，并在各目录的说明里写明出处。VIS30K 中若干示例图在原文里标注为 IEEE 版权、经许可使用；这里只作为该文图表的转换副本。

对照用的 PDF 图放在各篇的 `figures/` 目录。原文 LaTeX 没有放进仓库。需要重编对照 PDF 时，从 arXiv 取源：

```sh
curl -L -o agentstop.tgz https://arxiv.org/e-print/2605.15206
curl -L -o vis30k.tgz https://arxiv.org/e-print/2101.01036
```

TyPiSet 可直接读取 PNG、JPEG 和 PDF 图。每张解码图最多 8 MiB RGB，一篇文稿的图合计最多 192 MiB。PDF 图按裁切框栅格化后进入同一预算。差异记录在 [LAYOUT_DIFF.md](LAYOUT_DIFF.md)，逐项得分在 [TRACKING.md](TRACKING.md)。

在仓库根目录、已编译的 `typiset` 下：

```sh
typiset build papers/acm-agentstop/paper.md /tmp/acm.typs \
  --style papers/acm-agentstop/acm.scss --bib papers/acm-agentstop/references.bib \
  --font /usr/share/fonts/truetype/noto/NotoSerif-Regular.ttf \
  --font /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf \
  --font-bold /usr/share/fonts/truetype/noto/NotoSerif-Bold.ttf \
  --font-italic /usr/share/fonts/truetype/noto/NotoSerif-Italic.ttf \
  --font-bold-italic /usr/share/fonts/truetype/noto/NotoSerif-BoldItalic.ttf
typiset export /tmp/acm.typs /tmp/acm.pdf --target 612x792 --format pdf

typiset build papers/ieee-vis30k/paper.md /tmp/ieee.typs \
  --style papers/ieee-vis30k/ieee.scss --bib papers/ieee-vis30k/references.bib \
  --font /usr/share/fonts/truetype/liberation/LiberationSerif-Regular.ttf \
  --font /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf \
  --font-bold /usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf \
  --font-italic /usr/share/fonts/truetype/liberation/LiberationSerif-Italic.ttf \
  --font-bold-italic /usr/share/fonts/truetype/liberation/LiberationSerif-BoldItalic.ttf
typiset export /tmp/ieee.typs /tmp/ieee.pdf --target 612x792 --format pdf
```

本次对照结果：ACM 原文 20 页，TyPiSet 为 25 页；IEEE 原文 12 页，TyPiSet 为 12 页。逐项得分见 [TRACKING.md](TRACKING.md)。
