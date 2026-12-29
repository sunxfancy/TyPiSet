#pragma once
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

namespace typiset {
struct Target {
    int width, height;
    bool operator==(const Target&) const = default;
};

struct Profile {
    Target target;
    int margin, columns, size;
    int gutter = 0;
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
    figure
};

// Vector geometry in thousandths of an em, measured from the baseline.
struct MathBreak {
    int x;      // Original horizontal offset in thousandths of an em
    int offset; // Byte position of the next complete vector path
    int penalty;
};

struct Formula {
    int display, number, width, ascent, descent;
    std::string tex, paths;
    std::vector<MathBreak> breaks;
};

struct MathResult {
    Formula formula;
    std::string svg;
};

MathResult render_math(const std::string& source, bool display = false);

struct Raster {
    int width = 0, height = 0;
    std::string rgb;
};
enum class NodeStyle { text, heading, emphasis, step, equation, drawing, code, aligned };

struct Component {
    std::string command, anchor;
    NodeStyle style = NodeStyle::text;
    int indent = 0;
    // TYPS v9 element constraints, independent of the target page.
    std::string grid;
    int widthPercent = 100, captionTop = 0, panelIndex = 0, panelCount = 0;
};

struct PackageSource {
    std::string name, code;
    bool bibliography = false;
};

struct Span {
    int start, end, face;
};

// One matched declaration, in cascade order. Bounds are inclusive page points.
struct StyleRule {
    int min_width, max_width, min_height, max_height;

    enum Property { size = 1, face, inset, color, first_indent };

    int property, value;

    bool matches(Target t) const {
        return min_width <= t.width && t.width <= max_width && min_height <= t.height &&
               t.height <= max_height;
    }
};

struct Appearance {
    int size = 0, face = 0, inset = 0;
    std::vector<Span> spans;
    int color = -1, firstIndent = 0;

    std::vector<StyleRule> rules;

    bool active() const {
        return !rules.empty() || color != -1 || firstIndent || size || face || inset ||
               !spans.empty();
    }
};

// Half-open byte range in Block::text after math and inline markers are
// lowered.
struct LinkSpan {
    int start, end;
    std::string target;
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
};

struct FontGlyph {
    unsigned codepoint, gid;
    int advance;
};

struct FontResource {
    std::string name, data;
    std::vector<FontGlyph> glyphs;
    int style = 0; // 0 regular, 2 bold, 3 italic
};

struct Document {
    std::vector<Profile> profiles;
    std::vector<Block> blocks;
    bool article = false;
    std::vector<FontResource> fonts;
};
enum class Face { mono, roman, bold, italic };

struct Run {
    double offset, scale;
    std::string content;
    int face = 0; // scale == 0 denotes text, otherwise a vector outline
    int font = -1;
    unsigned gid = 0;
    double rise = 0;
    int advance = 0;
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
    std::string anchor;
    std::vector<LinkArea> links;
    int color = -1;
    bool bidi = false;
};

struct Layout {
    Target target;
    std::vector<std::vector<Line>> pages;
    std::vector<FontResource> fonts;
};

struct Stylesheet {
    std::vector<Profile> pages;
    std::string css;

    Stylesheet(std::vector<Profile> p = {}) : pages(std::move(p)) {}

    Stylesheet(std::initializer_list<Profile> p) : pages(p) {}
};

Stylesheet compile_styles(const std::filesystem::path& path);
Document compile(std::string markdown,
                 const std::string& script = {},
                 const Stylesheet& styles = {},
                 const std::filesystem::path& root = {},
                 const std::vector<PackageSource>& packages = {},
                 const std::vector<std::filesystem::path>& fonts = {},
                 const std::vector<std::filesystem::path>& bold_fonts = {},
                 const std::vector<std::filesystem::path>& italic_fonts = {});
void validate(const Document&);
std::string encode(const Document&);
Document decode(const std::string&);
Profile resolve(const Document&, Target);
Layout layout(const Document&, Target);
std::string pdf(const Layout&);
} // namespace typiset
