#pragma once
#include <string>
#include <string_view>

namespace typiset::engine {
int locale_id(std::string_view tag);
const char* locale_tag(int id);
const char* caption_word(int id, std::string_view kind);
std::string format_date(int locale, int year, int month, int day);
void apply_shorthands(std::string& text, int locale);
} // namespace typiset::engine
