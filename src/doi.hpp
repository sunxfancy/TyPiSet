#pragma once
#include <string_view>

namespace typiset {
inline constexpr std::size_t max_reference_url_bytes = 512;

// Reject whitespace, control bytes, queries and fragments in the persisted target.
inline bool doi_link(std::string_view url) {
    constexpr std::string_view prefix = "https://doi.org/10.";
    if (!url.starts_with(prefix) || url.size() > max_reference_url_bytes) {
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

// External actions use the same allowlist during compilation, archive
// validation and PDF emission, including pages loaded without the document.
inline bool reference_url(std::string_view url) {
    if (doi_link(url)) {
        return true;
    }
    if (url.size() > max_reference_url_bytes) {
        return false;
    }
    constexpr std::string_view roots[] = {"https://github.com/",
                                          "https://gitlab.com/",
                                          "https://zenodo.org/records/",
                                          "https://arxiv.org/abs/",
                                          "https://arxiv.org/pdf/"};
    for (auto root : roots) {
        if (!url.starts_with(root)) {
            continue;
        }
        auto path = url.substr(root.size());
        if (path.empty() ||
            path.find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-._~/") !=
                path.npos) {
            return false;
        }
        while (!path.empty()) {
            auto slash = path.find('/');
            auto part = path.substr(0, slash);
            if (part.empty() || part == "." || part == "..") {
                return false;
            }
            if (slash == path.npos) {
                break;
            }
            path.remove_prefix(slash + 1);
        }
        return true;
    }
    return false;
}
} // namespace typiset
