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

// ISO 7064 MOD 11-2 on the first 15 digits of a canonical ORCID iD.
// https://support.orcid.org/hc/en-us/articles/360006897674
inline bool orcid_link(std::string_view url) {
    constexpr std::string_view prefix = "https://orcid.org/";
    if (!url.starts_with(prefix) || url.size() != prefix.size() + 19) {
        return false;
    }
    url.remove_prefix(prefix.size());
    int remainder = 0;
    for (std::size_t i = 0; i < 18; ++i) {
        const char c = url[i];
        if (i % 5 == 4) {
            if (c != '-') {
                return false;
            }
        } else if (c >= '0' && c <= '9') {
            remainder = (remainder + c - '0') * 2 % 11;
        } else {
            return false;
        }
    }
    return url.back() == std::string_view("0123456789X")[(12 - remainder) % 11];
}

inline bool ascii_https_host(std::string_view host) {
    if (host.size() < 1 || host.size() > 253 || host.front() == '.' || host.back() == '.' ||
        host.find("..") != host.npos) {
        return false;
    }
    bool label = false, letter = false;
    for (unsigned char c : host) {
        if (c == '.') {
            if (!label) {
                return false;
            }
            label = false;
            continue;
        }
        const bool alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
        if (!alnum && c != '-') {
            return false;
        }
        if (c == '-' && !label) {
            return false;
        }
        label = true;
        letter = letter || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }
    return label && letter;
}

// Ordinary author-written https URLs: a host, no credentials, bounded length.
// Query strings and fragments are allowed. http, javascript and oversized
// targets stay rejected. Path segments may not be empty, "." or "..".
inline bool ordinary_https_url(std::string_view url) {
    constexpr std::string_view prefix = "https://";
    if (!url.starts_with(prefix) || url.size() > max_reference_url_bytes ||
        url.size() <= prefix.size()) {
        return false;
    }
    url.remove_prefix(prefix.size());
    if (url.find_first_of(" \t\r\n\\<>\"{}|^`") != url.npos) {
        return false;
    }
    for (unsigned char c : url) {
        if (c < 33 || c > 126) {
            return false;
        }
    }
    const auto host_end = url.find_first_of("/?#");
    auto host = url.substr(0, host_end);
    if (host.find('@') != host.npos || host.find(':') != host.npos || !ascii_https_host(host)) {
        return false;
    }
    if (host_end == url.npos) {
        return true;
    }
    auto rest = url.substr(host_end);
    const auto path_end = rest.find_first_of("?#");
    auto path = rest.substr(0, path_end);
    if (!path.empty()) {
        if (path.front() != '/') {
            return false;
        }
        path.remove_prefix(1);
        while (!path.empty()) {
            const auto slash = path.find('/');
            const auto part = path.substr(0, slash);
            if (part.empty() || part == "." || part == "..") {
                if (!(slash == path.npos && part.empty())) {
                    return false;
                }
                break;
            }
            if (slash == path.npos) {
                break;
            }
            path.remove_prefix(slash + 1);
        }
    }
    return true;
}

// Bibliography auto-linking keeps the original resolver and repository list.
inline bool bibliography_url(std::string_view url) {
    if (doi_link(url) || orcid_link(url)) {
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

// External actions use the same allowlist during compilation, archive
// validation and PDF emission, including pages loaded without the document.
inline bool reference_url(std::string_view url) {
    if (bibliography_url(url)) {
        return true;
    }
    if (!ordinary_https_url(url)) {
        return false;
    }
    // Keep the previous host-specific checks for resolver and repository names,
    // including lookalike hosts that only contain those names.
    constexpr std::string_view reserved[] = {"doi.org", "orcid.org", "github.com", "gitlab.com",
                                             "zenodo.org", "arxiv.org"};
    auto host = url.substr(8);
    host = host.substr(0, host.find_first_of("/?#"));
    for (auto name : reserved) {
        if (host == name || host.find(name) != host.npos) {
            return false;
        }
    }
    return true;
}
} // namespace typiset
