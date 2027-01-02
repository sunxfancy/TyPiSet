#pragma once
#include <typiset/error.hpp>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace typiset {
struct Target {
    int width = 0, height = 0;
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
    int margin = 0, columns = 1, size = 12;
    int gutter = 0;
    // margin is the top and the fallback for unspecified edges.
    int right = -1, bottom = -1, left = -1;
    MediaSize media;
    int column_gap = 16;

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
    table_head,
    table_row,
    figure,
    footnote
};

// Vector geometry in thousandths of an em, measured from the baseline.
struct MathBreak {
    int x = 0;      // Original horizontal offset in thousandths of an em
    int offset = 0; // Byte position of the next complete vector path
    int penalty = 0;
    bool operator==(const MathBreak&) const = default;
};

struct Formula {
    int display = 0, number = 0, width = 0, ascent = 0, descent = 0;
    std::string tex, paths;
    std::vector<MathBreak> breaks;
    bool operator==(const Formula&) const = default;
};

struct MathResult {
    Formula formula;
    std::string svg;
};

struct MathOptions {
    bool display = false;
    int column_width = 0;
    int font_size = 0;
};

MathResult render_math(const std::string& source, MathOptions options = {});

struct Raster {
    int width = 0, height = 0;
    std::string rgb;
    int pivot_x = 0;
    int pivot_y = 0;
    int ref_width = 0;
    int ref_height = 0;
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

    int width_percent = 100, caption_top = 0, panel_index = 0, panel_count = 0;
    bool operator==(const Component&) const = default;
};

enum class PackageKind { module, bibliography };

struct PackageSource {
    std::string name, code;
    PackageKind kind = PackageKind::module;
};

struct Span {
    int start = 0, end = 0, face = 0;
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
        column_span,
        folio,
        section_label,
        column_gap,
        break_before,
        break_inside,
        break_after,
        floating,
        hyphens,
        running_head,
        weight,
        slant,
        orphans,
        widows,
        citation_ranges,
        line_numbers,
        hanging_indent,
        bib_names,
        bib_style,
        bib_order,
        group_keep,
        group_before,
        group_after,
        caption_gap,
        panel_columns,
        panel_align,
        table_row_padding,
        table_rule_gap,
        panel_weight,
        inset_right,
        padding_left,
        padding_right,
        padding_top,
        padding_bottom,
        background,
        decoration,
        letter_spacing,
        font_family,
        white_space,
        border_width,
        border_color,
        word_spacing
    };

    Property property = size;
    int value = 0;
    bool operator==(const CssDeclaration&) const = default;
};

struct StyleRule {
    Condition condition;
    CssDeclaration declaration;
    bool operator==(const StyleRule&) const = default;
};

enum class TextAlign { automatic, left, center, right, justify };
enum class WhiteSpace { normal, nowrap, pre };

struct ParagraphStyle {
    int first_indent = 0;
    int hanging_indent = -1;
    // -1 inherits, 0 resets, 1..256 are points. Larger values encode
    // a unitless multiplier in thousandths plus 256.
    int line_height = -1;
    int margin_top = -1;
    int margin_bottom = -1;
    int balance = 0;
    TextAlign alignment = TextAlign::automatic;
    int hyphens = 0;
    WhiteSpace white_space = WhiteSpace::normal;
    bool operator==(const ParagraphStyle&) const = default;
};

struct BreakStyle {
    int before = 0;
    int inside = 0;
    int after = 0;
    int orphans = 2;
    int widows = 2;
    bool operator==(const BreakStyle&) const = default;
};

struct GroupStyle {
    int before = 0;
    int after = 0;
    int keep = 0; // 1 keeps this block, 2 also keeps the following sibling.
    bool operator==(const GroupStyle&) const = default;
};

struct BibliographyStyle {
    int names = 0;
    int style = 0;
    int order = 0;
    int citation_ranges = 0;
    bool operator==(const BibliographyStyle&) const = default;
};

struct PanelStyle {
    int columns = 0;
    int alignment = 0;
    int weight = 1;
    bool operator==(const PanelStyle&) const = default;
};

struct TableStyle {
    int row_padding = -1;
    int rule_gap = 0;
    bool operator==(const TableStyle&) const = default;
};

struct Padding {
    int left = -1;
    int right = -1;
    int top = -1;
    int bottom = -1;
    bool operator==(const Padding&) const = default;
};

struct BorderStyle {
    int width = 0;
    int color = -1;
    bool operator==(const BorderStyle&) const = default;
};

struct FontStyle {
    int weight = -1;
    int slant = -1;
    // Spacing is measured in thousandths of a point.
    int letter_spacing = 0;
    int word_spacing = 0;
    int family = 0; // 0 default, 1 serif, 2 monospace, 3 sans-serif.
    bool operator==(const FontStyle&) const = default;
};

struct Appearance {
    static constexpr int kFixedLeadingLimit = 256;
    static constexpr int kMaxLeading = kFixedLeadingLimit + 8000;
    int size = 0, face = 0, inset = 0, color = -1;
    int inset_right = 0, background = -1, decoration = 0;
    int column_span = 0, column_gap = -1, folio = 0, section_label = 0;
    int floating = 0, running_head = 0, line_numbers = 0, caption_gap = -1;
    ParagraphStyle paragraph;
    BreakStyle breaks;
    GroupStyle group;
    BibliographyStyle bibliography;
    PanelStyle panel;
    TableStyle table;
    Padding padding;
    BorderStyle border;
    FontStyle font;
    std::vector<Span> spans;
    std::vector<StyleRule> rules;
    std::size_t wire_rule_count() const;
    std::vector<StyleRule> wire_rules() const;
    void append_rule(StyleRule rule);
    void validate_style() const;
    Appearance resolved(Target target) const;

    bool active() const {
        return wire_rule_count() != 0 || color != -1 || paragraph.first_indent || size || face ||
               inset || !spans.empty();
    }

    bool operator==(const Appearance&) const = default;
};

// Half-open byte range in Block::text after math and inline markers are
// lowered.
struct LinkSpan {
    int start = 0, end = 0;
    std::string target;
    bool operator==(const LinkSpan&) const = default;
};

struct Block {
    int level = 0;
    std::string text;
    Role role = Role::normal;
    std::vector<Formula> formulas;
    Raster image;
    Component component;
    Appearance appearance;
    std::vector<LinkSpan> links;
    unsigned source_line = 0; // Transient manuscript line, before inline lowering.

    // Moving a block in the manuscript changes its trace, not its layout or stored content.
    bool operator==(const Block& other) const {
        return level == other.level && text == other.text && role == other.role &&
               formulas == other.formulas && image == other.image && component == other.component &&
               appearance == other.appearance && links == other.links;
    }
};

struct FontGlyph {
    unsigned codepoint = 0, gid = 0;
    int advance = 0;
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
enum class Face { mono, roman, bold, italic, bold_italic, sans };

struct Run {
    double offset = 0, scale = 0;
    std::string content;
    int face = 0; // scale == 0 denotes text, otherwise a vector outline
    int font = -1;
    unsigned gid = 0;
    double rise = 0;
    int advance = 0;
    bool discretionary_hyphen = false;
    // First fragment of a vector formula carries its source for PDF extraction.
    std::string math_source;
    double math_width = 0;
};

// Link fragments move with a line as the column and page breaks change.
struct LinkArea {
    double left, right;
    std::string target;
};

struct Line {
    int x = 0, y = 0, size = 0;
    std::string text;
    Face face = Face::mono;
    double spacing = 0;
    std::vector<Run> runs;
    Raster image;
    int draw_width = 0, draw_height = 0;
    int image_draw_width = 0, image_draw_height = 0;
    int image_shift_x = 0;
    int image_shift_y = 0;
    std::string anchor;
    std::vector<LinkArea> links;
    int color = -1;
    bool bidi = false;
    // Transient article navigation, omitted from standalone page records.
    unsigned heading_level = 0;
    std::string heading_text;
    size_t heading_source = 0;
    bool numbered_body_line = false;
    // Transient paragraph metadata for diagnostics after pagination.
    bool paragraph_start = false, paragraph_end = false, paragraph_row = false;
    bool last_line_too_short = false;
    int column_origin = 0;
    unsigned source_line = 0; // Transient manuscript block start for live preview.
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

    const std::vector<FontResource>& font_resources() const&& = delete;

    const std::vector<FontResource>& font_resources() const& {
        return shared_fonts ? *shared_fonts : fonts;
    }
};

struct Stylesheet {
    std::vector<Profile> pages;
    std::string css;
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
    unsigned source_line = 0;

    const std::string& content(const std::vector<XmlNode>& nodes) const {
        if (!payload && node >= nodes.size()) {
            throw Error(ErrorCode::range, "flow node out of range");
        }
        return payload ? *payload : nodes[node].text;
    }
};

struct DocumentIR {
    std::vector<XmlNode> nodes;
    std::vector<FlowLine> flow;
    std::vector<Profile> profiles;
};

struct FontSources {
    std::vector<std::filesystem::path> regular, bold, italic, bold_italic;
};

struct CompileOptions {
    std::string script;
    Stylesheet styles;
    std::filesystem::path root;
    std::vector<PackageSource> packages;
    FontSources fonts;
    int math_budget_mib = 12;
};

struct Compilation {
    DocumentIR ir;
    Document document;
};

struct CompilationReport {
    // Only a complete, validated snapshot can be returned. Warnings are nonfatal.
    std::optional<Compilation> result;
    std::vector<Diagnostic> diagnostics;
};

[[nodiscard]] CompilationReport compile_report(std::string markdown,
                                               const CompileOptions& options = {});

// compile_ir evaluates scripts once. lower_ir consumes root, fonts and the equation budget.
DocumentIR compile_ir(std::string markdown, const CompileOptions& options = {});
Document lower_ir(const DocumentIR& ir, const CompileOptions& options = {});
Compilation compile_snapshot(std::string markdown, const CompileOptions& options = {});
Document compile(std::string markdown, const CompileOptions& options = {});

// Pretty-print the ordered element tree used by cascade matching.
std::string dump_xml(const DocumentIR& ir);
// Expand Sass or SCSS to CSS, including @page rules, without parsing profiles.
std::string compile_css(const std::filesystem::path& path);
Stylesheet compile_styles(const std::filesystem::path& path);
void validate(const Document&);
std::string encode(const Document&);
Document decode(const std::string&);
Profile resolve(const Document&, Target);
Layout layout(const Document&, Target);

struct PdfOptions {
    bool include_outlines = true;
    bool include_metadata = true;
};

std::string pdf(const Layout&, PdfOptions options = {});
} // namespace typiset
