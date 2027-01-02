#pragma once
#include <typiset/typiset.hpp>
#include <set>

namespace typiset {
using FontPaths = std::vector<std::filesystem::path>;

struct SourceCache;
struct CompileCache;
DocumentIR transform(const std::string& input,
                     const std::string& css,
                     const std::string& script,
                     const std::vector<PackageSource>& packages,
                     const std::filesystem::path& root = {},
                     SourceCache* source = nullptr);

std::string list_paper_templates();
void init_paper(std::string_view name, const std::filesystem::path& directory);

Document parse_markdown(const DocumentIR& source, const std::filesystem::path& root);
std::vector<FontResource> subset_fonts(const FontPaths&,
                                       const std::set<unsigned>&,
                                       int,
                                       std::set<std::vector<unsigned>>,
                                       bool = false);

void embed_fonts(Document& doc, const FontSources& fonts);

// A null destination preserves fail-fast behavior for the throwing API.
class Diagnostics {
    std::vector<Diagnostic>* output_;
    size_t errors_ = 0;
    size_t warnings_ = 0;

  public:
    explicit Diagnostics(std::vector<Diagnostic>* output = nullptr) : output_(output) {}

    void add(Diagnostic diagnostic);

    bool failed() const {
        return errors_ != 0;
    }

    bool collecting() const {
        return output_ != nullptr;
    }
};

void prepare_math(Document&, Diagnostics&, const CompileCache*, CompileCache&, int);
// Requires isolated formulas. All spans in the resulting document use final byte offsets.
void lower_links(Document& doc, Diagnostics&);

void prepare_article(Document&,
                     bool chinese,
                     const Appearance& bibliography_heading,
                     int title_bib_order = 0);
std::string read_manuscript_file(const std::filesystem::path&, const std::string&);
void run_in_paper_headings(Document&);
Raster read_figure(const std::filesystem::path&, const std::string&, size_t&);
} // namespace typiset
