# C++ 模块与调用路径

[编码规范](CODING.zh-CN.md) · [公开头文件](../include/typiset) · [构建目标](../CMakeLists.txt) · [架构提案](ARCHITECTURE.zh-CN.md)

本文记录当前实现。下表中的文件均位于 [src](../src)。外部调用方只需包含 `include/typiset` 下对应功能的头文件。

## 三个构建目标

`typiset` 处理命令行和文件输入输出。完整构建通过 `typiset_compiler` 链接 `typiset_engine`，只读构建直接链接引擎。引擎可以使用已嵌入文档的资源、重排公式和导出 PDF，无需执行稿件脚本。

```mermaid
flowchart TD
  CLI["main.cpp · build"] --> C["compile_snapshot"]
  API["compile"] --> C
  C --> IR["compile_ir → DocumentIR"]
  IA["compile_ir"] --> IR
  C --> L["lower_validated → Document"]
  E["lower_ir · 外部 IR"] --> V["validate_ir"] --> L
  CLI --> W["encode_book · 保存 IR 和文档"]
  W --> B["TYPS 书籍"]
  B --> R["BookReader"]
  R --> D["Document / LogicalView"]
  R --> I["已索引页面"]
  B --> P["PublicationReader"]
  P --> Q["QueryView"]
  D --> A["layout / paginate"]
  Q --> A
  A --> O["Layout"]
  O --> PDF["pdf"]
  I --> PDF
```

## 编译与资源

| 修改点 | 文件 | 调用与接口约束 |
| --- | --- | --- |
| 命令行和模板 | main.cpp、paper_init.cpp | 在命令边界处理文件和参数。构建时用同一次编译产生的 IR 和文档写书。 |
| 编译阶段 | compiler.cpp、xml.cpp | `compile_ir` 规范化输入、运行转换、校验 IR。`dump_xml` 只读 IR。外部编辑 IR 后由 `lower_ir` 重新校验，内部直接消费已验证的快照。 |
| 增量构建 | incremental.hpp、compiler.cpp | 每个监听会话持有独立的 `CompileCache`，复用未变的段落、公式和字体轮廓。源码或样式变化超出可复用范围时重新解析。 |
| 脚本与语法 | script_runtime.cpp、native_syntax.cpp、syntax.cpp、package_natives.cpp | 运行时持有本次编译的包和目录。通过 `CompileOptions::root` 显式传入目录。语法解析使用 `syntax::Grammar`。QuickJS 声明与初始化共用 [native_module.hpp](../src/native_module.hpp) 的注册接口。 |
| 数值和语言 | numeric.cpp、units.cpp、i18n.cpp、localization.cpp | 前三者为脚本包提供数值、单位和词条服务。引擎的语言规则由 localization.cpp 提供，读端可以独立使用。 |
| 引文 | bibliography.cpp、bibliography_format.cpp、citation.cpp | 分别负责解析记录、显示格式和引用分组。新增文献类型时先确认改动属于记录字段还是显示规则。 |
| 稿件与样式 | styles.cpp、markdown.cpp、article.cpp、figure.cpp | 样式生成页面配置与 CSS。Markdown 阶段从 IR 生成块，读取图片，论文稿件再处理作者、编号和前向引用。 |
| 公式、链接与字体 | math.cpp、lower_links.cpp、font_selection.cpp、font_subset.cpp | 先隔离公式，再确定脚注和链接的 UTF-8 字节范围。处理行内标题后收集字形并生成字体子集。`FontSources` 持有各字形的路径列表，编译时按常量引用读取。 |

## 存储、检索与阅读

| 修改点 | 文件 | 调用与接口约束 |
| --- | --- | --- |
| 编解码 | book.cpp、format.cpp、objects.cpp | `decode` 在书籍入口识别容器。独立文档、书内数据和对象分块共用字段编码。压缩帧由容器层处理。只读取单块时无法校验全书引用。 |
| 发布与索引 | publication.cpp、search_segment.cpp | 发布层管理版本、目录和按需读块。检索层同时生成过滤器与位置索引。每次查询只准备一次模式，过滤器只负责排除不可能命中的段，命中位置由索引确认。 |
| 来源与阅读 | structure.cpp、reading.cpp | `DocumentCatalog` 按内容引用组合快照。`QueryView` 检查原文并持有命中块和字体，关闭读取器后仍可投影为主题、对比或证据视图。 |

## 布局与输出

| 修改点 | 文件 | 调用与接口约束 |
| --- | --- | --- |
| 入口与区域 | layout.cpp、flow.cpp | 入口按文档特性选择普通文本或文章排版。区域几何由 `RegionCursor` 处理。自定义页面可使用 `RegionProvider`。 |
| 整篇与局部 | typeset.cpp、layout_object.cpp、article_session.cpp、measurements.cpp | [compose_article](../src/article_layout.hpp) 返回完整布局，可用会话缓存。`measure_article_body` 需要明确的区域和正文范围，生成行盒与来源映射。断点归布局对象，文章编辑和缓存失效归会话。 |
| 行和字形 | paragraph.cpp、unicode_wrap.cpp、shaping.cpp、text_metrics.cpp、math_render.cpp | 行宽测量与绘制共享字距规则。Unicode 路径保留逻辑文本与视觉字形顺序。公式渲染供编译和重排复用。 |
| 块与页面 | block_layout.cpp、grid.cpp、composite_layout.cpp、pagination.cpp、page_decoration.cpp | 单块和表格产生行盒，复合块返回下一个未消费的位置，分页决定落页，最后添加页眉、页码和边注。 |
| PDF | pdf.cpp、pdf_document.cpp、pdf_content.cpp | 入口分配对象和链接目标。文档层返回标签样式，只有需要替换文本时才复制布局。页面层产生绘制指令和资源使用记录。 |

## 扩展时如何验证

- 新增编译阶段时检查 `compile` 与 `lower_ir(compile_ir(...))` 的一致性。新增脚本方法时保持名称和参数个数只定义一次。
- 新增文档特性时同步检查 [特性判断](../src/document_features.hpp)、格式版本、字段校验与往返测试。过滤器、索引和原文复核必须使用一致的大小写规则。
- 修改测量、分页或输出时比较增量与完整重排，并用只读构建验证导出。命令见[编码规范](CODING.zh-CN.md)。
- 新增实现文件时在 CMake 中明确唯一所属目标。用 `ctest --test-dir build -R architecture --output-on-failure` 检查目标归属、头文件循环与跨层依赖。检查范围为字面量包含路径，动态调用和链接关系还需要构建与行为测试。
