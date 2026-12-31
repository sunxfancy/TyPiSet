#pragma once
#include "pdf_fonts.hpp"
#include <array>
#include <set>

namespace typiset::pdf_detail {
inline constexpr const char* kBaseNames[] = {"F", "R", "B", "I", "BI", "S"};

struct FontResources {
    const std::vector<FontResource>& fonts;
    const std::vector<pdf_fonts::Coverage>& coverage;
    int math_font;
    int carrier_advance;
    const std::string& carrier_code;
};

struct PageContent {
    std::string stream;
    std::array<bool, 6> local{};
    std::set<std::pair<int, bool>> blend_states;
};

PageContent
paint_page(const std::vector<Line>& page, int page_w, int page_h, const FontResources& resources);
} // namespace typiset::pdf_detail
