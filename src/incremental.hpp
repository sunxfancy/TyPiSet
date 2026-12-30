#pragma once
#include <typiset/typiset.hpp>
#include "book_cache.hpp"
#include "outline_cache.hpp"
#include <map>
#include <unordered_map>

namespace typiset {
struct InlineText {
    std::string text;
    std::vector<std::string> expressions;
};

struct SourceCache {
    std::string source, css;
    DocumentIR ir;
    std::map<unsigned, NodeId> prose;
    bool reused = false;
};

DocumentIR incremental_ir(std::string markdown, SourceCache& cache,
                          const std::filesystem::path& root = {}, const Stylesheet& sheet = {});

struct CompileCache {
    SourceCache source;
    BookCache book;
    OutlineCache outlines;
    std::unordered_map<std::string, InlineText> paragraphs;
    std::map<std::pair<bool, std::string>, Formula> formulas;
    std::size_t reused_paragraphs = 0;
    std::size_t reused_formulas = 0;
};

void prepare_math(Document&, const CompileCache*, CompileCache&);

Document lower_incremental(const DocumentIR& ir,
                           CompileCache& cache,
                           const std::filesystem::path& root = {},
                           const std::vector<std::filesystem::path>& fonts = {},
                           const std::vector<std::filesystem::path>& bold = {},
                           const std::vector<std::filesystem::path>& italic = {},
                           const std::vector<std::filesystem::path>& bold_italic = {});
} // namespace typiset
