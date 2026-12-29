#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>
#include "compiler_internal.hpp"

namespace typiset {
static std::string alphabetic_section(int n) {
    std::string label;
    while (n > 0) {
        --n;
        label.push_back(static_cast<char>('A' + n % 26));
        n /= 26;
    }
    std::reverse(label.begin(), label.end());
    return label;
}

static std::string roman_section(int n) {
    if (n < 1 || n > 3999) {
        throw std::runtime_error("Roman section number outside 1..3999");
    }
    std::string result;
    constexpr std::pair<int, const char*> values[] = {{1000, "M"},
                                                      {900, "CM"},
                                                      {500, "D"},
                                                      {400, "CD"},
                                                      {100, "C"},
                                                      {90, "XC"},
                                                      {50, "L"},
                                                      {40, "XL"},
                                                      {10, "X"},
                                                      {9, "IX"},
                                                      {5, "V"},
                                                      {4, "IV"},
                                                      {1, "I"}};
    for (auto [value, digits] : values) {
        while (n >= value) {
            result += digits;
            n -= value;
        }
    }
    return result;
}

void prepare_article(Document& doc, bool chinese) {
    auto& blocks = doc.blocks;
    bool author_year = !blocks.empty() && blocks.front().text == "@cite-style author-year" &&
                       blocks.front().level == 0;
    if (author_year) {
        blocks.erase(blocks.begin());
    }
    if (blocks.empty() || blocks.front().level != 1) {
        throw std::runtime_error("expected # title after @article");
    }
    std::map<std::string, std::string> refs;
    std::map<std::string, Appearance> appearances;
    std::map<std::string, int> ids;
    std::vector<std::string> order;
    std::array<int, 7> counter{};
    Appearance bibliography_heading;
    bool roman_headings = false;
    bool body = false;
    std::vector<Block> result;
    const std::map<std::string, Role> tags = {{"@author", Role::author},
                                              {"@affiliation", Role::affiliation},
                                              {"@abstract", Role::abstract},
                                              {"@keywords", Role::keywords}};
    for (auto& b : blocks) {
        if (b.level == 1 && !result.empty()) {
            throw std::runtime_error("multiple article titles");
        }
        if (b.component.command.empty() && b.level == 0 && b.text.starts_with('@')) {
            auto sep = b.text.find(' ');
            if (sep == std::string::npos) {
                throw std::runtime_error("missing article field");
            }
            auto tag = b.text.substr(0, sep);
            b.text.erase(0, sep + 1);
            if (tag == "@ref") {
                auto pos = b.text.find(' ');
                if (pos == 0 || pos == std::string::npos || pos + 1 >= b.text.size() ||
                    !refs.emplace(b.text.substr(0, pos), b.text.substr(pos + 1)).second) {
                    throw std::runtime_error("invalid or duplicate reference");
                }
                appearances[b.text.substr(0, pos)] = b.appearance;
                continue;
            }
            if (body || !tags.contains(tag) || b.text.empty()) {
                throw std::runtime_error("unknown or misplaced front matter: " + tag);
            }
            b.role = tags.at(tag);
            if (b.role == Role::abstract) {
                b.text = (chinese ? "摘要：" : "Abstract.  ") + b.text;
            }
            if (b.role == Role::keywords) {
                b.text = (chinese ? "关键词：" : "Keywords: ") + b.text;
            }
        } else if (b.level != 1) {
            body = true;
            if (b.level >= 2) {
                if (b.level > 2 && !counter[b.level - 1]) {
                    throw std::runtime_error("skipped section level");
                }
                ++counter[b.level];
                std::fill(counter.begin() + b.level + 1, counter.end(), 0);
                std::string label;
                for (int i = 2; i <= b.level; ++i) {
                    label += (i == 2 ? "" : ".") + std::to_string(counter[i]);
                }
                if (b.level == 2 && !roman_headings && b.appearance.sectionLabel == 1) {
                    roman_headings = true;
                    bibliography_heading = b.appearance;
                    bibliography_heading.spans.clear();
                }
                if (b.appearance.sectionLabel == 2) {
                    label = alphabetic_section(counter[b.level]) + ".";
                } else if (b.appearance.sectionLabel == 1) {
                    label = roman_section(counter[b.level]) + ".";
                }
                b.text = label + "   " + b.text;
            }
        }
        if (b.component.style == NodeStyle::code) {
            result.push_back(std::move(b));
            continue;
        }
        std::string resolved;
        // Track boundaries before lowering link and emphasis markers. Number
        // every key even when its label disappears inside a range.
        int previous = 0;
        size_t run = 0, first_end = 0, prior_end = 0;
        size_t cursor = 0;
        for (;;) {
            auto start = b.text.find("[@", cursor);
            if (start == std::string::npos) {
                break;
            }
            if (author_year && !(start >= 1 && b.text[start - 1] == '\x05') &&
                !(start >= 3 && b.text[start - 3] == '\x05' && b.text[start - 2] == '\x02')) {
                throw std::runtime_error("author-year citation requires a prose context");
            }
            auto end = b.text.find(']', start + 2);
            if (end == std::string::npos) {
                throw std::runtime_error("unclosed citation");
            }
            auto key = b.text.substr(start + 2, end - start - 2);
            // Numeric page locators belong to the linked label, never to
            // the identity used for first-use numbering or bibliography order.
            std::string locator;
            if (!author_year) {
                const auto suffix = key.find(", p");
                if (suffix != key.npos) {
                    locator = key.substr(suffix);
                    key.resize(suffix);
                }
            }
            if (!ids.contains(key)) {
                order.push_back(key);
                ids.emplace(key, static_cast<int>(order.size()));
            }
            resolved.append(b.text, cursor, start - cursor);
            if (!author_year) {
                const int number = ids.at(key);
                if (b.appearance.citationRanges && locator.empty()) {
                    const auto prefix = "\x04"
                                        "bib:" +
                                        key + "\x05";
                    const bool styled = start >= 2 && b.text[start - 2] == '\x02';
                    const size_t skip = styled ? 2 : 0;
                    const size_t tail = end + 1 + (styled ? 1 : 0);
                    const size_t length = prefix.size() + skip;
                    if (start >= length &&
                        b.text.compare(start - length, prefix.size(), prefix) == 0 &&
                        tail < b.text.size() && b.text[tail] == '\x06') {
                        const auto begin = start - length;
                        if (run && number - previous == 1 && begin == prior_end + 2 &&
                            b.text.compare(prior_end, 2, ", ") == 0) {
                            ++run;
                            if (run >= 3) {
                                resolved.resize(first_end);
                                resolved += '-';
                                resolved.append(b.text, begin, length);
                            }
                        } else {
                            run = 1;
                        }
                        previous = number;
                        prior_end = tail + 1;
                    } else {
                        run = 0;
                    }
                } else {
                    run = 0;
                }
                resolved += "[" + std::to_string(number) + locator + "]";
                if (run == 1) {
                    first_end = resolved.size() + prior_end - (end + 1);
                }
            }
            cursor = end + 1;
        }
        if (cursor) {
            b.text = resolved + b.text.substr(cursor);
        }
        result.push_back(std::move(b));
    }
    if (!order.empty()) {
        result.push_back({2, chinese ? "参考文献" : roman_headings ? "REFERENCES" : "References"});
        result.back().appearance = std::move(bibliography_heading);
    }
    for (auto& key : order) {
        if (!refs.contains(key)) {
            throw std::runtime_error("undefined citation: " + key);
        }
        result.push_back({0,
                          (author_year ? std::string{} : "[" + std::to_string(ids.at(key)) + "] ") +
                              refs.at(key),
                          Role::reference});
        result.back().appearance = appearances.at(key);
        if (key.size() <= 92 &&
            key.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUV"
                                  "WXYZ0123456789_.:-") == key.npos) {
            result.back().component.anchor = "bib:" + key;
        }
    }
    blocks = std::move(result);
}
} // namespace typiset
