#pragma once
#include <string_view>

namespace typiset {
inline constexpr std::size_t max_doi_url_bytes = 512;
// Only DOI resolver links are permitted alongside internal destinations.
// Reject whitespace, control bytes, queries and fragments in the persisted target.
inline bool doi_link(std::string_view url) {
    constexpr std::string_view prefix = "https://doi.org/10.";
    if (!url.starts_with(prefix) || url.size() > max_doi_url_bytes) {
        return false;
    }
    url.remove_prefix(prefix.size());
    const auto slash = url.find('/');
    if (slash < 4 || slash > 9 || slash + 1 >= url.size() ||
        url.substr(0, slash).find_first_not_of("0123456789") != url.npos) {
        return false;
    }
    return url.substr(slash + 1).find_first_not_of(
               "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._;()/:") ==
           url.npos;
}
} // namespace typiset
