# TyPiSet Markdown

[English](MARKDOWN.md) · [文档目录](README.zh-CN.md) · [宿主文法](PARSER.zh-CN.md) · [项目首页](../README.zh-CN.md)

**草案 0.1 · 写作语言**。TyPiSet Markdown 由固定的宿主文法和可用 JavaScript 扩展的命令组成。宿主负责标题、段落、公式、表格、插图、XML 和指令边界。领域包负责 `@command` 与 `:::command` 的正文，以及各自的指令和行内写法。阅读器不执行 JavaScript。本文按当前编译器行为编写。[宿主文法](PARSER.zh-CN.md)记录通用指令头产生式。[格式草案](FORMAT.zh-CN.md)描述二进制文档。

## 1. 宿主语言与 JS 命令

文稿是 UTF-8 Markdown。编译器先运行可选的构建脚本，再在 QuickJS 中展开包命令，最后降为排版块。

1. **宿主 Markdown** 识别所有文档共用的结构：导入、论文字段、页面配置、井号标题、段落、独立公式、管道表格、独占一行的插图，以及 XML 子集。
2. **包命令** 独占一行，或带有明确边界的正文。宿主判定形式（`line`、`indent`、`fence` 或 `document`），把一次调用交给 JS 的 `parse`。包返回带类型的节点。这些节点继续参与样式和引用，其文本不会再按宿主 Markdown 解析。
3. **编译期 JS** 是唯一扩展点。`--package` 按文件名登记 ES 模块。`@import` 加载已登记的名称。`--script` 可以改写源字符串并直接注册命令。导入不会打开 Markdown 里写出的路径。

普通段落不会隐式切换语言。以 `@` 开头的段落，只有在宿主或已加载的包拥有该名称时才是指令。

```md
@import listings
@import units

# Notes

The bound is $M$. See [#limit].

@theorem #limit Mean bound
  The mean is at most $M$.

@convert 72 km/h -> m/s

:::code Sample
print("[#limit]")
:::
```

## 2. 源文件规则

输入为 UTF-8，可带 BOM。LF、CRLF 和 CR 统一为 LF。除换行和制表符外，拒绝其他 C0 控制字符。上限为 16 MiB 和 20 万行。XML 嵌套和 TeX 花括号深度上限均为 64。表格最多 16 列。指令头诊断的行号和列号从 1 开始。报错中的 expanded line 指领域包展开后的行号。

命令和围栏的行首缩进有意义。其余指令头周围的水平空白会被忽略。参见[解析测试](../tests/parser.cpp)。

## 3. 文档顺序

文首空行会被跳过。随后必须遵守以下顺序：

1. 零条或多条 `@import`。
2. 可选的 `@document command`，作为第一条正文，并吞掉文件剩余部分。
3. 可选的 `@article` 或 `@article zh-CN`。`@cite-style` 可以紧随其后。
4. 可选的 `@set`，必须写在包命令之前。
5. 正文：`@page`、标题、段落、公式、表格、插图、XML 和包命令。

正文之后再写 `@article` 会报错。内容开始后再导入也会报错。

## 4. 宿主块

### 4.1 标题与段落

ATX 标题由一至六个 `#`、一个空格或制表符和标题文字组成。单个 `#` 是文档标题（`h1`）。`##` 开启包含 `h2` 的 `section`。更深的标题开启嵌套的 `subsection`。论文模式会为 `##` 及以下标题编号，并拒绝跳级。

标题可以以 `{#id}` 结尾。标识为 1 至 96 个字母、数字或 `_`、`.`、`:`、`-`。

相邻的非空行合并为一段。中文行合并时不额外插入空格。空行结束段落。段内软换行变为空格。

CommonMark 的列表、引用块、缩进代码、Setext 标题和分隔线都按普通段落文字处理。

### 4.2 公式

行内公式用 `$...$` 或 `\(...\)`。`$` 后接空格时按原文保留。`\$` 表示字面美元符。独立公式以行首 `$$` 或 `\[` 开始，以 `$$` 或 `\]` 结束，可以跨行。公式内的 `\label{key}` 为其编号。正文中的 `\eqref{key}` 解析为该编号。无标签公式不编号。

宿主视为原文的包节点（`equation`、`aligned`、`code`、`drawing`、表格行）中的 TeX 和清单文本对 XML 不可见。

### 4.3 表格与插图

管道表格的每一行以 `|` 起止。表头之后是分隔行，每格至少三个短横线。各行列数必须一致。单元格可以含行内公式。单元格内的字面 `|` 不受支持。

独占一行的 `![caption](path)` 是带编号的插图。路径相对于文稿目录，且必须位于该目录之下。编译时解码 PNG 和 JPEG。每份文档的解码 RGB 预算为 8 MiB。

### 4.4 XML 子集

容器标签各占一行。独占一行的成对标签视为块。句内成对标签可以并列，不能嵌套。属性值加引号，其中可以包含 `>`。`x < y` 这类比较和 TeX 片段仍是普通文字。

`<ref target="id"/>` 插入交叉引用。块级和行内文本接受 `id`、`class`、`ref` 和 `label`。样式表按这些元素选择。见 [XML + CSS + Condition](CASCADE.zh-CN.md)。

## 5. 行内标记

| 写法 | 含义 | 归属 |
|---|---|---|
| `$...$`、`\(...\)` | 行内公式 | 宿主 |
| `[#id]` | 指向标题、包锚点或 XML `id` 的交叉引用 | [`refs.mjs`](../packages/refs.mjs) |
| `[##id]` | 句首交叉引用，英文名称首字母大写 | [`refs.mjs`](../packages/refs.mjs) |
| `[#a, #b, #c]` | 组合引用，排序并压缩连续编号 | [`refs.mjs`](../packages/refs.mjs) |
| `[@key]` | 文献引用。默认为数字。`@cite-style author-year` 之后为 `(Author, year)` | [`citations.mjs`](../packages/citations.mjs) |
| `[+@key]` | 叙述式引用 `Author (year)`，需要作者年份制 | [`citations.mjs`](../packages/citations.mjs) |
| `[@key author]`、`[@key year]` | 只输出作者或带括号的年份 | [`citations.mjs`](../packages/citations.mjs) |
| `<tag>...</tag>` | 一层行内 XML 元素 | 宿主 |
| `<ref target="id"/>` | 交叉引用 | 宿主 |

`**bold**`、`*italic*`、`` `code` ``、`[text](url)` 和自动链接都按原文显示。需要更换字形时，使用 XML 加样式表，或交给领域包。

## 6. 论文字段

`@article` 之后的第一个标题必须是单个 `#`。标题后、正文前可以写单行字段 `@author`、`@affiliation`、`@abstract` 和 `@keywords`。`@ref key text` 定义一条文献，该行文法在 [`bibliography.mjs`](../packages/bibliography.mjs)。`--bib` 把 BibTeX 记录追加为 `@ref` 行，并要求论文模式。引用未定义或键重复会导致编译失败。

`@article zh-CN` 切换中文标签、图注和并段规则。`@page width height margin columns size` 记录一套版式。同一尺寸重复定义会报错。

## 7. 包命令

登记的包名和命令名符合 `^[a-z][a-z0-9-]{0,47}$`。限定名写作 `package.command`。academic 和 algorithms 无需 `@import` 即可使用。其余随编译器提供的包在 `@import` 之后加载。普通导入暴露无冲突的短名称。设置别名后仅通过限定名调用。重复导入和命名空间冲突会报错。

```md
@import chemistry as chem
@chem.reaction 2H2 + O2 -> 2H2O
```

宿主判定一次调用的形式：

| 形式 | 边界 |
|---|---|
| `line` | `@command` 后的参数作为 `title`，`body` 为空。 |
| `indent` | 下一非空行缩进两空格或一个制表符。去掉一级缩进。内部空行保留。退回原缩进时结束。 |
| `fence` | `:::command` 开始正文。相同缩进的单独一行 `:::` 结束。更深的结束标记按原文保留。不能嵌套。 |
| `document` | 导入后的 `@document command` 吞掉剩余文件。命令必须声明 `document: true`。 |

`@set command key=value ...` 在命令执行前配置 `label`、`counter`、`scope` 和 `style`。重复键会报错。命令可以在标题前写 `#id`。锚点必须唯一，并且需要标签或标题。

宿主保留名称为 `article`、`page`、`ref`、`author`、`affiliation`、`abstract`、`keywords`、`set`、`import` 和 `document`。

## 8. JavaScript 包

`--package file.mjs` 以文件主名登记模块。文档必须 `@import` 该名称后模块才会执行。默认导出是命令表。每条命令提供 `parse(input, node)`，并可设置 `label`、`counter`、`scope`、`style` 和 `document`。宿主文法只识别调用边界，正文语言由包解析器负责。

始终启用的语法模块不是命令表。[`citations.mjs`](../packages/citations.mjs) 负责 `@cite-style` 和 `[@key]`。[`refs.mjs`](../packages/refs.mjs) 负责 `[#id]`。[`bibliography.mjs`](../packages/bibliography.mjs) 负责 `@ref` 和 BibTeX。

`input` 被冻结，包含 `locale`、`form`、`title`、`body`、`anchor`、`number`、`reference`、`config`、`line` 和 `readTable`。`parse` 同步返回非空节点数组。

| 构造函数 | 结果 |
|---|---|
| `node.text(text, indent?)` | 段落 |
| `node.emphasis(text, indent?)` | 强调段落 |
| `node.heading(text)` | 标题行 |
| `node.step(text, indent?)` | 编号步骤 |
| `node.equation(tex)` | 独立公式 |
| `node.aligned(left, right, meta)` | 对齐公式行 |
| `node.code(text)` | 原样清单行 |
| `node.row(cells, header?, grid?)` | 表格行，2 至 16 格，格内不能有 `\|` |
| `node.drawing(width, height, primitives)` | 矢量绘图 |
| `node.image(path, caption, options?)` | 插图 |
| `node.panel(path, caption, options)` | 组合图中的子图 |

包可以 `export const styles`，导出同步回调表。样式表用 `typiset-js: name` 指定回调。回调接收 `tag`、`attrs`、`index`、`ordinal` 和 `text`，返回属性对象。文档用语由[翻译包](../packages/locales/)提供。包可以 `import {heading, t} from 'typiset:/packages/i18n.mjs'`。数值、单位、刻度、表格展开、统计和文献内核在 C++ 中实现，并通过 `typiset:native` 导出。

```js
export default {
  note: {
    document: true,
    parse({form, title, body}, node) {
      const text = form === 'line' ? title : body;
      return text.trim().split(/\r?\n/).filter(s => s.trim()).map(s => node.text(s.trim()));
    }
  }
};
```

`--script build.js` 是普通脚本。它读取全局字符串 `markdown`，求值结果必须是 Markdown 字符串。它可以调用 `typiset.math`、`typiset.style`、`typiset.configure` 和 `typiset.package`。只加载可信脚本和包。参见[自定义解析器示例](../examples/domains.md)和 [stats.mjs](../examples/stats.mjs)。

### 第三方翻译包

用 `typiset build paper.md paper.typs --package korean.mjs` 注册文件。在文档开头导入后，译文仅对当前文档生效。纯翻译包无需默认导出。请使用覆盖目标语言的字体。

```js
// korean.mjs
export const locales = {
  ko: {Theorem: '정리', Lemma: '보조정리', Proof: '증명', References: '참고문헌'}
};
```

```markdown
@import korean
@locale ko-KR
@theorem #bound
  A ≤ B.

See [#bound].
```

也可在包中从 `typiset:/packages/i18n.mjs` 导入 `registerLocale`，调用 `registerLocale('ko', {Figure: '그림'})` 动态补充词条。键名参考[英文词表](../packages/locales/en.mjs)，译文必须是字符串。后导入的同语言同名词条优先。查找从地区到基础语言，再回退到英文。可用 `@article ko-KR` 选择文章语言。翻译包只扩展脚本文案，排版使用已有的基础语言编号，未支持的语言使用英文编号。

内置包和第三方包都导出 `locales`，并可导出 `localeOptions`。编译器自动注册[内置清单](../packages/locales/index.mjs)中的模块，再按文档导入顺序注册第三方包。例如，以下包继承德语词条和格式，只替换一个术语和日期格式，并增加别名 `austrian`。

```js
// regional.mjs
export const locales = {'de-AT': {Lemma: 'Hilfssatz'}};
export const localeOptions = {
  'de-AT': {
    aliases: ['austrian'],
    formatDate: (year, month, day) => day + '.' + month + '.' + year
  }
};
```

可选规则包括 `heading`、`academicHeading`、`stepReference`、`joinList`、`pluralize`、`formatDate`、`pageWord`、`pageReference` 和缩写表 `abbreviations`。回调参数见[格式化函数](../packages/format.mjs)。动态注册时可将同一组选项作为 `registerLocale` 的第三个参数。

## 9. 随编译器提供的命令

| 包 | 命令 | 导入 |
|---|---|---|
| academic | `theorem`、`lemma`、`proposition`、`corollary`、`definition`、`example`、`assumption`、`proof`、`remark` | 默认 |
| algorithms | `algorithm` | 默认 |
| align | `align` | `@import align` |
| tables | `table` | `@import tables` |
| figures | `figure`、`panels` | `@import figures` |
| listings | `code` | `@import listings` |
| charts | `bars`、`line` | `@import charts` |
| flow | `flow` | `@import flow` |
| circuit | `circuit` | `@import circuit` |
| sequence | `sequence`、`timing` | `@import sequence` |
| gantt | `gantt` | `@import gantt` |
| plot | `plot` | `@import plot` |
| units | `measure`、`convert` | `@import units` |
| chemistry | `reaction` | `@import chemistry` |
| statistics | `summary` | `@import statistics` |

每个包定义自己的正文语言。宿主文法不解释这些行。完整文稿见[示例集](../examples/README.zh-CN.md)。

## 10. 阅读器看到什么

展开之后，编译器写出 `.typs` 文档。脚本、包源码和选择器留在编译端。阅读器排版语义块、公式、图像和已记录的样式。新包可以增加写作语法而不改阅读器，只要它输出上表中的节点类型。
