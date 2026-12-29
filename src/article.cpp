#include <algorithm>
#include <array>
#include <map>
#include <set>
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

namespace {
struct Citation {
    size_t end;
    std::string key, locator;
};

// Numbering and rendering must use the same key even with a page locator.
Citation read_citation(const std::string& text, size_t start, bool author_year) {
    const auto end = text.find(']', start + 2);
    if (end == text.npos) {
        throw std::runtime_error("unclosed citation");
    }
    Citation result{end, text.substr(start + 2, end - start - 2), {}};
    if (!author_year) {
        const auto suffix = result.key.find(", p");
        if (suffix != result.key.npos) {
            result.locator = result.key.substr(suffix);
            result.key.resize(suffix);
        }
    }
    return result;
}

class SectionNumbers {
    std::array<int, 7> counters{};
    int last_level = 1;
    int hidden_level = 0;
    int main_sections = 0;
    int appendices = 0;
    bool appendix = false;

  public:
    std::string next(int level, int style, bool chinese) {
        if (level < 2 || level > 6 || level > last_level + 1) {
            throw std::runtime_error("skipped section level");
        }
        if (style == 4 && level != 2) {
            throw std::runtime_error("appendix numbering requires h2");
        }
        last_level = level;
        // Structural nesting remains valid even without a printed counter.
        if (hidden_level && level > hidden_level) {
            return {};
        }
        hidden_level = style == 3 ? level : 0;
        if (hidden_level) {
            return {};
        }
        std::fill(counters.begin() + level + 1, counters.end(), 0);
        if (level == 2) {
            appendix = style == 4;
            counters[2] = appendix ? ++appendices : ++main_sections;
        } else {
            ++counters[level];
        }
        if (appendix && level == 2) {
            return (chinese ? "附录 " : "Appendix ") + alphabetic_section(appendices);
        }
        if (style == 2) {
            return alphabetic_section(counters[level]) + ".";
        }
        if (style == 1) {
            return roman_section(counters[level]) + ".";
        }
        std::string label = appendix ? alphabetic_section(appendices) : std::to_string(counters[2]);
        for (int i = 3; i <= level; ++i) {
            label += "." + std::to_string(counters[i]);
        }
        return label;
    }
};
} // namespace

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
    // For author order the compiler emits reference rows in sorted order.
    // Reserve numbers only for cited keys, before resolving forward links.
    if (blocks.front().appearance.bibOrder != 0) {
        std::set<std::string> cited;
        std::vector<std::string> keys;
        for (const auto& block : blocks) {
            const auto& text = block.text;
            if (block.level == 0 && block.component.command.empty() && text.starts_with("@ref ")) {
                keys.push_back(text.substr(5, text.find(' ', 5) - 5));
                continue;
            }
            if (block.component.style == NodeStyle::code) {
                continue;
            }
            size_t cursor = 0;
            while ((cursor = text.find("[@", cursor)) != text.npos) {
                auto citation = read_citation(text, cursor, author_year);
                cited.insert(std::move(citation.key));
                cursor = citation.end + 1;
            }
        }
        for (const auto& key : keys) {
            if (!cited.contains(key)) {
                continue;
            }
            order.push_back(key);
            ids.emplace(key, static_cast<int>(order.size()));
        }
    }
    SectionNumbers sections;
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
                if (b.level == 2 && !roman_headings && b.appearance.sectionLabel == 1) {
                    roman_headings = true;
                    bibliography_heading = b.appearance;
                    bibliography_heading.spans.clear();
                }
                const auto label = sections.next(b.level, b.appearance.sectionLabel, chinese);
                if (!label.empty()) {
                    b.text = label + "   " + b.text;
                }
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
            const auto [end, key, locator] = read_citation(b.text, start, author_year);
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
