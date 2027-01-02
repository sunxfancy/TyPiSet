# TYPS v17 · 分块文档与分页索引

[English](BOOK.md) · [C++ 接口](../include/typiset/book.hpp) · [性能测试](../tests/book_benchmark.py)

## 一次构建，多版式跳页

~~~sh
typiset build examples/cascade.md demo.typs --style examples/cascade.scss --index 320x600 --index 595x842
typiset indexes demo.typs
typiset export demo.typs first.pdf --target 320x600 --format pdf --page 1
typiset export demo.typs full.pdf --target 361x600 --format pdf
~~~

编译器默认限制公式绘制路径的累计大小为 12 MiB。公式密集的书籍可用 `typiset build INPUT.md OUTPUT.typs --math-budget-mib 128` 或设置 `CompileOptions::math_budget_mib`，取值为 1 到 512 的整数。每处公式都会计入，总内存占用可能高于该值。

命令行默认写 v17。显式传入的尺寸列表决定哪些版式带索引。省略时使用文档声明的所有版式，无声明时使用 595×842 pt。索引绑定整页尺寸，页码从 1 开始。`indexes` 按行输出尺寸和页数。`--page` 只接受已索引的尺寸，越界或不匹配时报错。单页 PDF 保留页内链接，去掉指向其他页的链接。读者 API 保留原始链接数据。

不指定 `--page` 时，导出会读取完整排版数据并重新排版，支持其他尺寸，以及 v1–v14 与 v16 旧文件。独立阅读器不执行 JS 或 SCSS。索引页使用构建时确定的逐页绘制结果，包含图像、表格、公式、字形位置和页码，不需要从前面的分页状态恢复。每增加一个索引尺寸都会增加构建时间和存储量。

## 检索与合并

v15 输入先用 `upgrade` 转换一次。新构建的书已包含索引。跨修订时请显式指定不变的文档标识，并在修改后更新修订号。缺省标识使用确定性内容指纹，内容相同的输入可能合并为一份。显式锚点提供稳定的节点键，无锚点时使用修订内块序号。

~~~sh
typiset upgrade old.typs converted.typs
typiset build examples/article.md article.typs --document-id article --revision 1
typiset merge library.typs converted.typs article.typs
typiset merge combined.typs library.typs article.typs
typiset search combined.typs "research"
typiset shelves combined.typs
typiset search combined.typs "research" --shelf 0 --shelf 1
~~~

`shelves` 列出本库的书架编号、子书架和直属书目，最后一行是根书架。可重复指定 `--shelf`，按库内修订顺序检索多个子树的并集。范围重叠时同一修订只查一次，省略选项则检索全库。合并后请重新查看书架编号。

检索按块内字面子串匹配，忽略 ASCII 字母大小写。输出依次为文档标识、修订、节点键、UTF-8 起始字节和结束字节，结束位置不包含在内。每个独立修订只检索一次。范围包括图注等块文本，不含图片 OCR 和公式源码。合并书库可直接检索、继续合并或通过 [C++ 接口](../include/typiset/publication.hpp) 读取对象。导出预排页面和访问编译树仍需使用原书。

新书库最多包含 16384 个独立修订，仍受 8 MiB 根目录和 100 万帧上限约束。最多 256 个修订时保持 `TYPSNAP2`，超过时写入 `TYPSNAP5`，需要新版阅读器。旧版 `TYPSNAP3` 和 `TYPSNAP4` 仍可读取和合并。三种分段格式均在修订表和书架表之间按顺序记录每 256 个修订的首帧号加一，零表示该段没有位图。

`TYPSNAP3` 每段用一个 `INV6` 帧。`TYPSNAP4` 将非空段切为 128 个连续的 `IPG6` 帧，按哈希桶编号递增。每页以四字节标记、从零开始的段号和页号（两个小端 u32）开头，按每八个修订一组存放该页的位图。每组占 512 字节，末页为 504 字节。`TYPSNAP5` 的 `IPG7` 保持相同页头与页边界，页内按桶优先排列，同一桶的各组字节相邻。通过书架和三字节过滤后，仅加载查询涉及的页。每页解压后最大为 16 KiB 加 12 字节页头，缓存保留至阅读器关闭。

新写入的修订在块文本合计达到 4096 字节时生成六字节组倒排位图。v17 和 `TYPSNAP2` 的根目录前最后一帧若未被目录中的对象引用，则是可选的 `INV6` 帧。按修订顺序每八个一组，每组 65528 字节，每个哈希桶用一个字节标记八个修订，低位对应较早的修订。查询达到六个 UTF-8 字节时，阅读器按需解压并缓存涉及的位图帧，取查询前 64 字节内的连续六字节组求交。哈希碰撞只会增加候选，仍需精确核验。短查询沿用三字节组过滤。合并只需重映射位图和复制已有压缩对象，无需解析正文。旧库和短文本缺少位图时按全一列处理，保留原来的检索路径。

常规修订使用 `BLK1` 检索段。段头后是变长正整数块数。正文不足 32 KiB 或只有一个块时，直接读取候选修订的块文本。其余修订按整块累计到至少 8 KiB 后分组，末组可更小。每组存放末块的下一序号和 1024 字节三字节组过滤表。候选在原文字节上用字面查找或 KMP 核验，匹配不会跨块。只读取覆盖文本的压缩帧，跳过独立附件。

中文长篇可使用 `HOT1`，需要新版阅读器。正文至少 64 KiB，且 U+3400–4DBF、U+4E00–9FFF 汉字的 UTF-8 字节占比至少一半时，按修订统计单字和块内相邻双字组合，允许重叠。每类从出现至少 64 次的前八项中依次选取，频次相同按编码降序。位置表和共享块长度表合计预算为原文 UTF-8 字节的 7%，其中扣除块长度等开销后单字最多占四分之三。整条放不下就跳过，不截断位置。没有入选词时保留 `BLK1`。

`HOT1` 的块数之后是词项数、块长度表的字节数、各块字节长度和各词项。每项依次记录首字码点加一（单字用 1）、末字码点、位置串字节数及位置串。位置以跨块累计的 UTF-8 起点差分编码，初值为 -1，所有字段均为变长正整数。完整命中表内词项时直接回源。其余查询仍逐块核验，块组用 512 字节三字节组和 256 字节六字节组过滤，仅标记从 UTF-8 字符边界开始的窗口。阅读器最多缓存 16 个解压后的高频段，总计不超过 2 MiB。

老书的 `POS1` 位置段可继续使用。合并不会自动缩小旧位置段。要获得完整压缩收益，请从源文档重新构建。相同修订须有一致的压缩正文、清单、键表和三字节过滤表，合并保留首次出现的检索段。

## 检索性能测试

详见[两阶段体积与耗时对照](SEARCH_BENCH.zh-CN.md)。

在项目根目录使用 Release 构建。无参数运行时，从英文架构文档抽样生成每本 64 KiB 的合成文本，每 16 本组成一个书架，依次合并到 16、128 和 1024 本。`--large` 改用 10000 本、每本 16 KiB，先在独立阅读器上测首个书架，再测全库。也可直接指定已有书库和查询词。同一阅读器上，first_ms 记录每条查询首次耗时，包含可能触发的倒排表加载。first_bytes 和 first_expanded 分别记录本次首次查询的逻辑读取量与解压量，单位为字节。median_ms 为随后 11 次的中位数。merge_ms 包含输入读取与合并编码，不含输出写盘。打开文件单独计时，查询不含终端输出。limit=0 表示本测试遍历全部命中。chunks 和 bytes 是最后一轮读取的帧数和逻辑字节数，包含节点键表。系统文件缓存可能已预热。

~~~sh
cmake --build build --target typiset_search_bench
build/typiset_search_bench
build/typiset_search_bench --large
build/typiset_search_bench combined.typs "research" "index"
~~~

## 阅读命中段落

以下命令适用于 v17 单书和合并书库。预览按点计算视口并输出相交行。使用 `--pdf` 对全部选段分页导出。

~~~sh
typiset read library.typs topic "research" --target 320x600 --top 0
typiset read library.typs compare "research" --target 840x600 --pdf compare.pdf
typiset read library.typs evidence "research" --target 595x842 --pdf evidence.pdf
typiset read library.typs topic "research" --target 480x720 --html reader.html
~~~

打开 `reader.html`，点击正文查看来源。**来源追踪**控制点击时显示的层级，**阅读进度**独立控制滚动或点击后保存在浏览器 localStorage 的位置。重新打开同一路径时恢复。清除位置保留设置，关闭则清除并停止记录。浏览器限制本地文件存储时可通过本地 HTTP 服务打开。HTML 按目标宽度断行，支持行内公式与图片。

### 限制来源追踪层级

~~~sh
typiset build paper.md paper.typs --trace source
typiset read paper.typs topic "research" --target 480x720 --html reader.html --trace source
~~~

导出时用 `--trace` 限制写入 HTML 的定位数据和菜单选项。各级包含上一级的信息。切换页面菜单只改变显示或进度记录，分享前请按需要重新导出。

| 导出上限 | 新增信息 |
|---|---|
| `revision` | 文档和修订 |
| `section` | 最近的所属标题和章节键，无标题时为文档根 |
| `block` | 内容块键 |
| `line`（默认） | 排版行在块内的 UTF-8 字节范围 |
| `source` | Markdown 文件名和从 1 开始的源码行号 |

源码级需要用 `--trace source` 编译单书。编译器在书的 IR 根节点中保存文件名和块内字节到行号的映射，不写入目录路径或额外的原稿副本。连续普通文本行合并后仍能按点击位置区分。内联标记和宏展开等无法逐字对应时标注来源块起始行。脚本变换后不能核对的内容不提供精确映射。

主题视图按来源修订分组，比较视图按相同锚点或无锚点命中顺序配对，证据视图列出来源键、字节范围与链接目标。详见[架构设计第 4.1 节](ARCHITECTURE.zh-CN.md)。

## 从书架选段到离线教材

~~~sh
typiset build examples/math.md math.typs --document-id math --revision 1 --trace source
typiset build examples/figures.md figures.typs --document-id figures --revision 1 --trace source
typiset merge library.typs math.typs figures.typs
typiset library library.typs reader.html
~~~

打开 reader.html，可筛选书架、搜索、收藏、创建个人书架、切换字号和批注。展开段落下的“批注与选段”，按顺序加入段落，点击“下载选段计划”。浏览器按路径保存进度、书架和批注，可导出批注 JSON。浏览器限制本地存储时可用本地 HTTP 服务。

**HTML 包含整个书库**，适合小型书库，输出上限 128 MiB。筛选只改变显示范围。仅分发选段时先出版新书，再从新书生成 HTML。浏览器使用本机字体，支持矢量公式、图片和简化表格。精确分页、复杂表格和脚注请使用新书的 PDF。

亦可将下列计划保存为 selection.typlan，选取数学段落及引用插图的段落。

~~~text
TYPLAN1
item density math 1 block/5 0 1 "" ""
item image figures 1 block/4 0 1 "" ""
after density
~~~

~~~sh
typiset pin library.typs selection.typlan pinned.typlan
typiset read-plan library.typs topic pinned.typlan --target 480x720 --html selected.html --trace source
typiset publish library.typs pinned.typlan course.typs course 1
typiset extract-plan course.typs restored.typlan
typiset export course.typs course.pdf --target 595x842 --format pdf
typiset merge next.typs course.typs library.typs
~~~

- item 后依次为项名、文档、修订、节点、子树开关、祖先开关、对照组名、区分大小写的过滤子串。开关用 0 或 1。字符串按 C++ std::quoted 规则转义，空串写为 ""。计划上限 8 MiB。
- after 项名 和 require 上下文名 文档 修订 节点 修饰最近一项，可以重复。空修订可在 pin 或 publish 末尾追加文档和修订对绑定，例如 math 1 figures 1。固定计划依赖原书库。缺少必要上下文、循环和空结果会阻止写出。
- read-plan 可选主题、对照或证据视图。独立教材按逻辑顺序出版，包含指定的祖先和上下文、完整表格和组图、内部链接传递引用的目标、相关文档的嵌入字体。分发前请核对依赖范围。锚点重新编号，重复引用指向首次出现。第一份来源决定页面配置。
- 新书是可检索和重排的 v17 单书。IR 记录选段及来源，根节点保存已绑定计划。提取计划需要保留单书。修改内容或来源时请更新修订号。
- 带追踪的新书和教材在键表末尾使用 SRC1 扩展，按块保存来源标识、文件名和行范围。合并后仍支持 --trace source。旧书仅在 IR 保存映射时，须从原稿重建再合并。混合书库对缺少映射的块显示缺失。没有匹配映射时导出报错。分发前请核对文件名和计划元数据。扩展键表需要新版阅读器。

## 内存与持久化

~~~cpp
#include <typiset/book.hpp>

void inspect(const std::filesystem::path& path) {
    typiset::BookReader reader(path);
    const auto root = reader.node(0);
    const auto first = reader.flow_line(0);
    const auto target = reader.indexes().at(0).target;
    const auto page = reader.page(target, 1);
    const auto io = reader.stats();
}
~~~

- `encode_book(ir, doc, {.targets = targets})` 要求传入同一次构建的 `compile_ir()` 和 `lower_ir()` 结果。`ir()` 恢复完整编译快照，包括 XML 元素顺序、属性、文本、行内节点、已匹配的基础样式、按优先级排序的条件声明、阅读顺序、前缀、可选行内容及样式表页面配置。原始 Sass 变量、选择器源码、JS 和构建回调不打包。若将快照重新交给编译器，外部图像路径等构建输入仍须可用。阅读和重排使用已嵌入的资源。
- `document()` 或 `decode(bytes)` 恢复用于重排的 `Document`。旧的 `encode(Document)` 保持 v1–v14 行为，并在行内 span 带有颜色或下划线时写入 v16，不具备源树，不能用于无损重写 v17。 独立重排文档用 v17 保存图片轴点与参考尺寸，用 v18 保存绘图背景。读取时检查前 12 字节，区分 v17 文档标志与书库分块数。需要这些字段的对象清单采用 OB18，其余沿用 OB16。
- `node()` 和 `flow_line()` 按从零开始的下标查询，各缓存最近一组。`page()` 仅取目标页，遇到嵌入字体时额外装入并缓存文档字体包。`stats()` 统计累计请求字节、解压字节和数据块数，文件系统的预读和缓存可能改变物理 I/O。

## 文件布局

~~~text
header (24 B)  = "TYPS" | u32(17) | u32(count) | u64(directory) | u32(check)
data           = independent Zstandard frames
directory      = count × [u32(id) | u64(offset) | u32(stored) | u32(raw) | u32(check)]
manifest       = last frame, id = count - 1
page chunk ID  = profile.first + physical_page - 1
entry offset   = directory + 24 × chunk_ID
~~~

整数采用小端序。校验使用 32 位 FNV-1a，文件头覆盖前 20 字节，目录项覆盖前 20 字节的哈希与压缩帧哈希的异或。用于发现意外损坏，不提供来源认证。分块顺序依次为每组 128 个 XML 节点、每组 128 条阅读顺序记录、出版物帧（键表、对象、清单、检索段与目录）、可选字体包、各版式连续排列的页面及最终清单。清单记录节点数、行数、重排数据起点与数量、字体包 ID、页面配置及各版式尺寸、起始块和页数。

这是可定位文件格式。打开时读取文件头和清单，不扫描整张目录。每个目标页只需要一次定长目录查找和对应的数据帧。暂不支持只有顺序访问能力的实时输入、自动为新尺寸后台制索引或任意书签跨尺寸映射。构建仍完整排版每个索引尺寸。单帧解压上限 32 MiB，完整 IR 上限 128 MiB，重排数据上限 256 MiB，正文上限 8 MiB，单图 RGB 上限 8 MiB，合计 192 MiB。

## 测量方法

~~~sh
python tests/book_benchmark.py build/Release/typiset.exe build-reader/Release/typiset.exe --blocks 5000
python tests/book_benchmark.py build/Release/typiset.exe build-reader/Release/typiset.exe --blocks 10000
~~~

Windows、MSVC Release、独立阅读器、PyMuPDF。样本采用重复的英文段落，每 100 段插入表格，每 250 段插入一张相同的 PNG。每次查询创建新进程、打开文件并导出一个单页 PDF。操作系统缓存开启。首页、指定页、末页各测 30 次，另测 100 次固定种子随机跳页。每本书比较 103 页与全书 PDF 对应页的文字和像素。压缩率与耗时不代表照片集、其他平台或冷磁盘表现。

| Pages | Bytes | Page 1 p95 | Page 2345 p95 | Page 2345 requested bytes | Random p95 |
|---:|---:|---:|---:|---:|---:|
| 3147 | 1481273 | 11.13 ms | 8.55 ms | 476 | 11.88 ms |
| 6294 | 2981189 | 10.30 ms | 8.74 ms | 476 | 10.37 ms |

## 双尺寸索引与嵌入字体

在 5000 段测试命令末尾加上 `--dual --font NotoSerif.ttf`。每次单页导出必须仅读取三个块（清单、页面和字体包）。每种尺寸各抽取 103 页，与完整导出结果比对文字和像素。上述合成文档使用测试字体时为 24,638,660 字节。每次计时包含新进程启动和 PDF 导出，保留操作系统缓存。下表是实测样本，不作为性能门槛。

| 尺寸 | 页数 | Windows 随机跳页 P95 | WSL Linux 随机跳页 P95 | 第 2345 页请求字节数 |
|---|---:|---:|---:|---:|
| 300×420 | 4018 | 14.81 ms | 2.01 ms | 10377 |
| 240×360 | 5736 | 14.03 ms | 1.71 ms | 7731 |

### 页面缓存

每个阅读器的所有索引尺寸共享默认 4 MiB 的缓存，最多保留最近使用的 32 条页面记录。调用 `set_page_cache_bytes(0)` 可清空并关闭缓存。命中时直接从缓存解码，返回的布局在页面被淘汰后仍可独立使用。`stats().page_hits` 是累计命中次数。`cached_pages` 和 `cached_page_bytes` 统计当前缓存的未压缩页面记录，不含字体、容器开销和已返回的布局。`BookIO` 结构已扩展，C++ 客户端需要重新编译。

### 连续翻页

用 `cmake --build build-reader --config Release --target typiset_navigation` 构建可选的测试程序。在双索引命令末尾加上 `--navigation build-reader/Release/typiset_navigation.exe`（Linux 单配置构建使用 `build-reader/typiset_navigation`）。每种缓存配置启动一个新进程。两种尺寸交替前进各八页，再按原路回翻。计时只覆盖 `BookReader::shared_page` 调用，进程峰值驻留内存包含测试程序自身。PDF 渲染和导出另行测试。

下表记录提交 `4a4ba9c` 使用可编辑 `page` 接口时的基线。双索引样本的 9,754 次回翻全部命中缓存。请求字节数从 48,892,560 降至 24,449,554，缓存页面数据峰值为 2,460,381 字节。结果与翻页顺序和操作系统缓存有关。

| 平台 | 缓存 MiB | 前进 P95 微秒 | 回翻 P95 微秒 | 进程峰值 KiB |
|---|---:|---:|---:|---:|
| Windows | 0 | 67.1 | 65.8 | 7396 |
| Windows | 4 | 69.0 | 47.1 | 8460 |
| WSL Linux | 0 | 52.6 | 51.9 | 6292 |
| WSL Linux | 4 | 56.0 | 38.9 | 8200 |

只读翻页使用 `reader.shared_page(target, number)`。此时 `Layout::fonts` 为空，通过 `layout.font_resources()` 访问只读字体包，普通布局也支持该访问方法。缓存淘汰或阅读器销毁后，页面仍保留字体包。需要独立编辑字体时使用 `reader.page`。索引单页导出和连续翻页测试使用 `shared_page`。`Layout` 结构已扩展，C++ 客户端需要重新编译。

### 同时保留 32 页中文布局

安装 PyMuPDF 后运行 `python tests/retained_fonts.py COMPILER NAVIGATION FONT`，依次传入编译器、上述翻页测试程序和中文字体路径。合成正文循环使用 4096 个不同汉字。两种接口各自启动独立进程，关闭页面缓存。程序在导出前记录进程峰值驻留内存，然后导出全部 32 页，逐页检查两份 PDF 的字节是否一致，并验证可提取中文。

| 平台 | 字体 | 可编辑接口峰值 KiB | 共享接口峰值 KiB |
|---|---|---:|---:|
| Windows | Noto Serif SC | 60808 | 8716 |
| Windows | Source Han Sans CN | 75592 | 9536 |
| WSL Linux | Noto Serif SC | 60864 | 8080 |
| WSL Linux | Source Han Sans CN | 75536 | 9056 |

独立阅读器也会链接 HarfBuzz 字体子集库。对于至少 256 KiB 的嵌入字体，当 PDF 中标称和塑形条目总数小于原标称字形数的一半时，导出器会尝试裁剪字体并保留字形编号。裁剪失败或未减小体积时使用原字体。32 页测试逐页与完整导出比对文字和像素。在 Windows 上，Noto Serif SC 样本的首页由 1,672,524 字节缩小至 114,599 字节。TYPS 存储格式不变。

在多页驻留测试中加入 `--math` 可验证中文塑形文字与可复制公式的混排。只嵌入实际引用的字体，公式选择所需的标称字形也纳入精简后的字符映射。
