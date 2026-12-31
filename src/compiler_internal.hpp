#pragma once
#include <typiset/typiset.hpp>
#include <set>

namespace typiset {
using FontPaths = std::vector<std::filesystem::path>;

DocumentIR transform(const std::string& input,
                     const std::string& css,
                     const std::string& script,
                     const std::vector<PackageSource>& packages,
                     const std::filesystem::path& root = {});

// Borrowed for the duration of one compilation.
struct FontSources {
    const FontPaths& regular;
    const FontPaths& bold;
    const FontPaths& italic;
    const FontPaths& bold_italic;
};

struct Compilation {
    DocumentIR ir;
    Document document;
};

// Keep the saved IR and its lowered document tied to one script evaluation.
Compilation compile_snapshot(std::string markdown,
                             const std::string& script,
                             const Stylesheet& sheet,
                             const std::vector<PackageSource>& packages,
                             const std::filesystem::path& root,
                             FontSources fonts);
void init_paper(std::string_view name, const std::filesystem::path& directory);

Document parse_markdown(const DocumentIR& source, const std::filesystem::path& root);
std::vector<FontResource> subset_fonts(const FontPaths&,
                                       const std::set<unsigned>&,
                                       int,
                                       std::set<std::vector<unsigned>>,
                                       bool = false);

void embed_fonts(Document& doc, FontSources fonts);
void prepare_math(Document&);
// Requires isolated formulas. All spans in the resulting document use final byte offsets.
void lower_links(Document& doc);

void prepare_article(Document&,
                     bool chinese,
                     const Appearance& bibliography_heading,
                     int title_bib_order = 0);
std::string read_manuscript_file(const std::filesystem::path&, const std::string&);
void run_in_paper_headings(Document&);
Raster read_figure(const std::filesystem::path&, const std::string&, size_t&);
} // namespace typiset
