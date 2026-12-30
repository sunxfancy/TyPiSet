#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace typiset::i18n {
std::string resolve_locale(std::string_view locale);
std::string translate(std::string_view locale, std::string_view key);
std::string label(std::string_view locale, std::string_view name);
std::string heading(std::string_view locale,
                    std::string_view reference,
                    std::string_view title);
std::string academic_heading(std::string_view locale,
                             std::string_view reference,
                             std::string_view title,
                             bool proof);
std::string step_reference(std::string_view locale, std::string_view reference, int step);
std::string join_list(std::string_view locale, const std::vector<std::string>& items);
std::string pluralize(std::string_view locale, std::string_view name);
std::string author_list(std::string_view locale, const std::vector<std::string>& names);
} // namespace typiset::i18n
