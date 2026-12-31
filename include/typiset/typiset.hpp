#pragma once
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace typiset {
struct Target {
    int width, height;
    bool operator==(const Target&) const = default;
};

// Optional physical dimensions in thousandths of a PDF point. Zero uses
// the corresponding integer target dimension. Targets remain lookup keys.
struct MediaSize {
    int width = 0, height = 0;
    bool operator==(const MediaSize&) const = default;
};

struct Profile {
    Target target;
    int margin, columns, size;
    int gutter = 0;
    // margin is the top and the fallback for unspecified edges.
    int right = -1, bottom = -1, left = -1;
    MediaSize media;
    int columnGap = 16;

    int right_margin() const {
        return right < 0 ? margin : right;
    }

    int bottom_margin() const {
        return bottom < 0 ? margin : bottom;
    }

    int left_margin() const {
        return left < 0 ? margin : left;
    }

    bool separate_edges() const {
        return right_margin() != margin || bottom_margin() != margin || left_margin() != margin;
    }

    // Reserved outside the legal column range. Uniform records stay byte-identical.
    static constexpr int edge_marker = 0x4d47;
    static constexpr int gap_marker = 0x4741;
    bool operator==(const Profile&) const = default;
};
enum class Role {
    normal,
    author,
    affiliation,
    abstract,
    keywords,
    reference,
    tableHead,
    tableRow,
    figure,
    footnote
};

// Vector geometry in thousandths of an em, measured from the baseline.
struct MathBreak {
    int x;      // Original horizontal offset in thousandths of an em
    int offset; // Byte position of the next complete vector path
    int penalty;
    bool operator==(const MathBreak&) const = default;
};

struct Formula {
    int display, number, width, ascent, descent;
    std::string tex, paths;
    std::vector<MathBreak> breaks;
    bool operator==(const Formula&) const = default;
};

struct MathResult {
    Formula formula;
    std::string svg;
};

MathResult render_math(const std::string& source,
                       bool display = false,
                       int column_width = 0,
                       int font_size = 0);

struct Raster {
    int width = 0, height = 0;
    std::string rgb;
    int pivotX = 0;
    int pivotY = 0;
    int refWidth = 0;
    int refHeight = 0;
    bool operator==(const Raster&) const = default;
};
enum class NodeStyle { text, heading, emphasis, step, equation, drawing, code, aligned };

struct Component {
    std::string command, anchor;
    NodeStyle style = NodeStyle::text;
    int indent = 0;
    // TYPS v9 element constraints, independent of the target page.
    std::string grid;

    // The table head stores tracks followed by an optional plain caption.
    std::string_view tracks() const {
        return std::string_view(grid).substr(0, grid.find(';'));
    }

    std::string_view continuation() const {
        auto split = grid.find(';');
        return split == grid.npos ? std::string_view{} : std::string_view(grid).substr(split + 1);
    }

    int widthPercent = 100, captionTop = 0, panelIndex = 0, panelCount = 0;
    bool operator==(const Component&) const = default;
};

struct PackageSource {
    std::string name, code;
    bool bibliography = false;
};

struct Span {
    int start, end, face;
    int color = -1;
    int decoration = 0;
    bool operator==(const Span&) const = default;
};

// Bounds are inclusive page points, independent of margins and columns.
struct Condition {
    int min_width = 0, max_width = 20000, min_height = 0, max_height = 20000;

    bool matches(Target t) const {
        return min_width <= t.width && t.width <= max_width && min_height <= t.height &&
               t.height <= max_height;
    }
    bool operator==(const Condition&) const = default;
};

struct CssDeclaration {
    enum Property : int {
        size = 1,
        face,
        inset,
        color,
        first_indent,
        line_height,
        margin_top,
        margin_bottom,
        balance,
        alignment,
        columnSpan,
        folio,
        sectionLabel,
        columnGap,
        breakBefore,
        breakInside,
        breakAfter,
        floating,
        hyphens,
        runningHead,
        weight,
        slant,
        orphans,
        widows,
        citationRanges,
        lineNumbers,
        hangingIndent,
        bibNames,
        bibStyle,
        bibOrder,
        groupKeep,
        groupBefore,
        groupAfter,
        captionGap,
        panelColumns,
        panelAlign,
        tableRowPadding,
        tableRuleGap,
        panelWeight,
        insetRight,
        paddingLeft,
        paddingRight,
        paddingTop,
        paddingBottom,
        background,
        decoration,
        letterSpacing,
        fontFamily,
        whiteSpace,
        borderWidth,
        borderColor,
        wordSpacing
    };

    Property property;
    int value;
    bool operator==(const CssDeclaration&) const = default;
};

struct StyleRule {
    Condition condition;
    CssDeclaration declaration;
    bool operator==(const StyleRule&) const = default;
};

struct Appearance {
    int size = 0, face = 0, inset = 0;
    std::vector<Span> spans;
    int color = -1, firstIndent = 0;

    std::vector<StyleRule> rules;

    // Whole points. -1 keeps automatic leading and block spacing.
    // -1 is unset, 0 resets inherited leading, 1..256 are whole points.
    // Higher values encode a unitless multiplier in thousandths above 256.
    static constexpr int fixedLeadingLimit = 256;
    static constexpr int maxLeading = fixedLeadingLimit + 8000;
    int lineHeight = -1, marginTop = -1, marginBottom = -1;

    int balance = 0;
    int alignment = 0;
    int columnSpan = 0;
    int folio = 0;
    int sectionLabel = 0;
    int columnGap = -1;

    int breakBefore = 0;
    int breakInside = 0;
    int breakAfter = 0;
    int floating = 0;
    int hyphens = 0;
    int runningHead = 0;
    int weight = -1, slant = -1;
    int orphans = 2, widows = 2;
    int citationRanges = 0;
    int lineNumbers = 0;
    int bibNames = 0;
    int bibStyle = 0;
    int bibOrder = 0;
    int groupBefore = 0, groupAfter = 0;
    int captionGap = -1;
    int panelColumns = 0, panelAlign = 0;
    int tableRowPadding = -1;
    int tableRuleGap = 0;
    int panelWeight = 1;
    int groupKeep = 0;      // 1 keeps this block, 2 also keeps the following sibling.
    int hangingIndent = -1; // Implicit reference indent until text-indent is specified.
    int insetRight = 0;
    int paddingLeft = -1, paddingRight = -1, paddingTop = -1, paddingBottom = -1;
    int background = -1;
    int decoration = 0;
    int letterSpacing = 0; // Thousandths of a point between glyphs.
    int fontFamily = 0;    // 0 default, 1 serif, 2 monospace, 3 sans-serif
    int whiteSpace = 0;    // 0 normal, 1 nowrap, 2 pre
    int borderWidth = 0;
    int borderColor = -1;
    int wordSpacing = 0; // Extra thousandths of a point added to each space.
    std::size_t wire_rule_count() const;
    std::vector<StyleRule> wire_rules() const;
    void append_rule(StyleRule rule);
    void validate_style() const;
    Appearance resolved(Target target) const;

    bool active() const {
        return wire_rule_count() != 0 || color != -1 || firstIndent || size || face || inset ||
               !spans.empty();
    }
    bool operator==(const Appearance&) const = default;
};

// Half-open byte range in Block::text after math and inline markers are
// lowered.
struct LinkSpan {
    int start, end;
    std::string target;
    bool operator==(const LinkSpan&) const = default;
};

struct Block {
    int level;
    std::string text;
    Role role = Role::normal;
    std::vector<Formula> formulas;
    Raster image;
    Component component;
    Appearance appearance;
    std::vector<LinkSpan> links;
    unsigned sourceLine = 0; // Transient manuscript line, before inline lowering.
    // Moving a block in the manuscript changes its trace, not its layout or stored content.
    bool operator==(const Block& other) const {
        return level == other.level && text == other.text && role == other.role &&
               formulas == other.formulas && image == other.image && component == other.component &&
               appearance == other.appearance && links == other.links;
    }
};

struct FontGlyph {
    unsigned codepoint, gid;
    int advance;
    bool operator==(const FontGlyph&) const = default;
};

struct FontResource {
    std::string name, data;
    std::vector<FontGlyph> glyphs;
    int style = 0; // 0 regular, 2 bold, 3 italic, 4 bold italic
    bool operator==(const FontResource&) const = default;
};

struct Document {
    std::vector<Profile> profiles;
    std::vector<Block> blocks;
    bool article = false;
    std::vector<FontResource> fonts;
};
enum class Face { mono, roman, bold, italic, boldItalic, sans };

struct Run {
    double offset, scale;
    std::string content;
    int face = 0; // scale == 0 denotes text, otherwise a vector outline
    int font = -1;
    unsigned gid = 0;
    double rise = 0;
    int advance = 0;
    bool discretionaryHyphen = false;
    // First fragment of a vector formula carries its source for PDF extraction.
    std::string mathSource;
    double mathWidth = 0;
};

// Link fragments move with a line as the column and page breaks change.
struct LinkArea {
    double left, right;
    std::string target;
};

struct Line {
    int x, y, size;
    std::string text;
    Face face = Face::mono;
    double spacing = 0;
    std::vector<Run> runs;
    Raster image;
    int drawWidth = 0, drawHeight = 0;
    int imageDrawWidth = 0, imageDrawHeight = 0;
    int imageShiftX = 0;
    int imageShiftY = 0;
    std::string anchor;
    std::vector<LinkArea> links;
    int color = -1;
    bool bidi = false;
    // Transient article navigation, omitted from standalone page records.
    unsigned headingLevel = 0;
    std::string headingText;
    size_t headingSource = 0;
    bool numberedBodyLine = false;
    // Transient paragraph metadata for diagnostics after pagination.
    bool paragraphStart = false, paragraphEnd = false, paragraphRow = false;
    bool lastLineTooShort = false;
    int columnOrigin = 0;
};

struct PaperMetadata {
    std::string title, summary, keywords;
    std::vector<std::string> authors;
};

struct Layout {
    Target target;
    std::vector<std::vector<Line>> pages;
    std::vector<FontResource> fonts;
    PaperMetadata paper;
    MediaSize media;
    std::shared_ptr<const std::vector<FontResource>> shared_fonts;

    const std::vector<FontResource>& font_resources() const {
        return shared_fonts ? *shared_fonts : fonts;
    }
};

struct Stylesheet {
    std::vector<Profile> pages;
    std::string css;

    Stylesheet(std::vector<Profile> p = {}) : pages(std::move(p)) {}

    Stylesheet(std::initializer_list<Profile> p) : pages(p) {}
};

// Arena indices are local to one compilation. Node zero is the document root.
using NodeId = unsigned;

struct XmlNode {
    NodeId parent = 0;
    std::vector<NodeId> children;
    std::string tag, text;
    std::vector<std::pair<std::string, std::string>> attributes;
    bool inline_element = false;
    Appearance css;
};

// Reading order can differ from arena order, e.g. inline descendants.
// Ordinary lines read their text from the node. Raw syntax and expanded
// inline spans carry a separate payload. Prefixes encode block metadata.
struct FlowLine {
    NodeId node = 0;
    std::string prefix;
    std::optional<std::string> payload;
    unsigned sourceLine = 0; // Compiler only. Zero for generated rows.

    const std::string& content(const std::vector<XmlNode>& nodes) const {
        return payload ? *payload : nodes.at(node).text;
    }
};

struct DocumentIR {
    std::vector<XmlNode> nodes;
    std::vector<FlowLine> flow;
    std::vector<Profile> profiles;
};

void set_manuscript_root(const std::filesystem::path& root);
DocumentIR compile_ir(std::string markdown,
                      const std::string& script = {},
                      const Stylesheet& styles = {},
                      const std::vector<PackageSource>& packages = {},
                      const std::filesystem::path& root = {});
Document lower_ir(const DocumentIR& ir,
                  const std::filesystem::path& root = {},
                  const std::vector<std::filesystem::path>& fonts = {},
                  const std::vector<std::filesystem::path>& bold_fonts = {},
                  const std::vector<std::filesystem::path>& italic_fonts = {},
                  const std::vector<std::filesystem::path>& bold_italic_fonts = {});

// Pretty-print the ordered element tree used by cascade matching.
std::string dump_xml(const DocumentIR& ir);
// Expand Sass or SCSS to CSS, including @page rules, without parsing profiles.
std::string compile_css(const std::filesystem::path& path);
Stylesheet compile_styles(const std::filesystem::path& path);
Document compile(std::string markdown,
                 const std::string& script = {},
                 const Stylesheet& styles = {},
                 const std::filesystem::path& root = {},
                 const std::vector<PackageSource>& packages = {},
                 const std::vector<std::filesystem::path>& fonts = {},
                 const std::vector<std::filesystem::path>& bold_fonts = {},
                 const std::vector<std::filesystem::path>& italic_fonts = {},
                 const std::vector<std::filesystem::path>& bold_italic_fonts = {});
void validate(const Document&);
std::string encode(const Document&);
Document decode(const std::string&);
Profile resolve(const Document&, Target);
Layout layout(const Document&, Target);
std::string pdf(const Layout&);
} // namespace typiset
