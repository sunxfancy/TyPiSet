#pragma once
#include <quickjs.h>
#include <typiset/typiset.hpp>

namespace typiset {
using FontPaths = std::vector<std::filesystem::path>;

int package_exports(JSContext* context, JSModuleDef* module, bool declare);

DocumentIR transform(const std::string& input,
                     const std::string& css,
                     const std::string& script,
                     const std::vector<PackageSource>& packages);
Document parse_markdown(const DocumentIR& source, const std::filesystem::path& root);
void embed_fonts(Document& doc,
                 FontPaths paths,
                 const FontPaths& bold_fonts,
                 const FontPaths& italic_fonts,
                 const FontPaths& bold_italic_fonts);
void prepare_math(Document&);
void prepare_article(Document&, bool chinese, const Appearance& bibliography_heading);
void run_in_paper_headings(Document&);
Raster read_figure(const std::filesystem::path&, const std::string&, size_t&);
} // namespace typiset
