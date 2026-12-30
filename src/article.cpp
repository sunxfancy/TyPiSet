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
    bool in_appendix() const {
        return appendix;
    }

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

void prepare_article(Document& doc, bool chinese, const Appearance& bibliography_heading, int title_bib_order) {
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
    std::set<std::string> skip_bibliography_order;
    for (const auto& block : blocks) {
        const auto& text = block.text;
        if (block.level == 0 && block.component.command.empty() &&
            text.starts_with("@ref-skip-order ")) {
            const auto end = text.find(' ', 16);
            if (end != std::string::npos && end > 16) {
                skip_bibliography_order.insert(text.substr(16, end - 16));
            }
        }
    }
    // For author order the compiler emits reference rows in sorted order.
    // Reserve numbers only for cited keys, before resolving forward links.
    const int bib_order =
        blocks.front().appearance.bibOrder ? blocks.front().appearance.bibOrder : title_bib_order;
    if (bib_order != 0) {
        std::set<std::string> cited;
        std::vector<std::string> keys;
        for (const auto& block : blocks) {
            const auto& text = block.text;
            if (block.level == 0 && block.component.command.empty() &&
                (text.starts_with("@ref ") || text.starts_with("@ref-skip-order "))) {
                const size_t start = text.starts_with("@ref-skip-order ") ? 16 : 5;
                keys.push_back(text.substr(start, text.find(' ', start) - start));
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

    struct SectionRef {
        std::string number;
        bool appendix;
    };

    std::map<std::string, SectionRef> section_refs;
    std::array<std::string, 7> section_path;
    const bool roman_headings = bibliography_heading.sectionLabel == 1;
    const int paper = blocks.front().appearance.paper;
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
            if (tag == "@ref" || tag == "@ref-skip-order") {
                auto pos = b.text.find(' ');
                if (pos == 0 || pos == std::string::npos || pos + 1 >= b.text.size() ||
                    !refs.emplace(b.text.substr(0, pos), b.text.substr(pos + 1)).second) {
                    throw std::runtime_error("invalid or duplicate reference");
                }
                appearances[b.text.substr(0, pos)] = b.appearance;
                continue;
            }
            if (tag == "@running-left" || tag == "@running-right") {
                if (body || b.text.empty() || b.text.size() > 180) {
                    throw std::runtime_error("unknown or misplaced front matter: " + tag);
                }
                b.component.anchor = tag == "@running-left" ? "run:left" : "run:right";
                result.push_back(std::move(b));
                continue;
            }
            if (body || !tags.contains(tag) || b.text.empty()) {
                throw std::runtime_error("unknown or misplaced front matter: " + tag);
            }
            b.role = tags.at(tag);
            if (b.role == Role::abstract) {
                const char* label = chinese ? "摘要："
                                    : paper == 1 ? "Abstract  "
                                    : paper == 2 ? "Abstract—"
                                    : paper == 3 ? ""
                                    : paper == 4 ? "ABSTRACT. "
                                    : paper >= 5 && paper <= 9 ? ""
                                                 : "Abstract.  ";
                b.text = std::string(label) + b.text;
            }
            if (b.role == Role::keywords) {
                const char* label = chinese ? "关键词："
                                    : paper == 1 ? "Keywords  "
                                    : paper == 2 ? "Index Terms—"
                                    : paper == 8 ? "Index Terms—"
                                    : paper == 3 || paper == 4 ? ""
                                                 : "Keywords: ";
                b.text = std::string(label) + b.text;
            }
        } else if (b.level != 1) {
            if (b.level >= 2) {
                body = true;
            }
            if (b.level >= 2) {
                const auto label = sections.next(b.level, b.appearance.sectionLabel, chinese);
                std::string number = label;
                if (number.ends_with('.')) {
                    number.pop_back();
                }
                const bool appendix = sections.in_appendix();
                if (appendix && b.level == 2) {
                    number = label.substr(label.find(' ') + 1);
                } else if (b.level > 2 && label.ends_with('.')) {
                    number = section_path[b.level - 1] + "-" + number;
                }
                section_path[b.level] = number;
                const auto anchor = b.text.find('\x07');
                const auto end = b.text.find('\x08', anchor);
                if (!number.empty() && end != std::string::npos) {
                    const auto id = b.text.substr(anchor + 1, end - anchor - 1);
                    section_refs.emplace(id, SectionRef{number, appendix});
                }
                if (!label.empty()) {
                    const bool dotted = (paper == 4 || paper == 7 || paper == 8) &&
                                        !appendix && !label.ends_with('.');
                    b.text = label + (dotted ? ". " : "   ") + b.text;
                }
                if ((paper == 2 || paper == 3) && b.level == 2 && !appendix) {
                    bool anchor = false;
                    for (char& c : b.text) {
                        if (c == '\x07') {
                            anchor = true;
                        } else if (c == '\x08') {
                            anchor = false;
                        } else if (!anchor && c >= 'a' && c <= 'z') {
                            c = static_cast<char>(c - 'a' + 'A');
                        }
                    }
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
        size_t run = 0;
        size_t first_end = 0;
        size_t prior_end = 0;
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
        if (paper >= 5 && paper <= 9 && b.role == Role::abstract) {
            Block heading{2, chinese ? "摘要" : paper == 8 ? "ABSTRACT" : "Abstract"};
            heading.appearance.size = paper == 5 ? 12 : paper == 7 ? 9 : 10;
            heading.appearance.face = int(Face::bold);
            heading.appearance.alignment = paper == 7 ? 1 : 2;
            // Apply the abstract's opening space before its heading.
            heading.appearance.marginTop = std::max(0, b.appearance.marginTop);
            b.appearance.marginTop = 0;
            heading.appearance.marginBottom = paper == 5 ? 11 : paper == 9 ? 1 : 6;
            result.push_back(std::move(heading));
        }
        result.push_back(std::move(b));
    }
    if (paper == 2) {
        std::vector<Block> collapsed;
        collapsed.reserve(result.size());
        for (size_t i = 0; i < result.size();) {
            if (result[i].role != Role::author) {
                collapsed.push_back(std::move(result[i++]));
                continue;
            }
            std::vector<std::string> names;
            std::vector<std::string> notes;
            Appearance author_style = result[i].appearance;
            while (i < result.size() && result[i].role == Role::author) {
                names.push_back(result[i].text);
                ++i;
                std::vector<std::string> parts;
                while (i < result.size() && result[i].role == Role::affiliation) {
                    parts.push_back(result[i].text);
                    ++i;
                }
                if (parts.empty()) {
                    continue;
                }
                const std::string& institution = parts.front();
                auto found = std::find_if(notes.begin(), notes.end(), [&](const std::string& note) {
                    return note.starts_with(institution);
                });
                std::string detail = names.back();
                for (size_t p = 1; p < parts.size(); ++p) {
                    detail += ", " + parts[p];
                }
                if (found == notes.end()) {
                    notes.push_back(institution + ". " + detail);
                } else {
                    *found += "; " + detail;
                }
            }
            std::string line;
            for (size_t n = 0; n < names.size(); ++n) {
                if (n) {
                    line += n + 1 == names.size() ? ", and " : ", ";
                }
                line += names[n];
            }
            for (size_t n = 0; n < notes.size(); ++n) {
                line += "[^aff" + std::to_string(n + 1) + "]";
            }
            Block author{0, std::move(line), Role::author};
            author.appearance = author_style;
            collapsed.push_back(std::move(author));
            for (size_t n = 0; n < notes.size(); ++n) {
                collapsed.push_back(
                    {0, "[^aff" + std::to_string(n + 1) + "]: " + notes[n]});
            }
        }
        result = std::move(collapsed);
    }
    if (!order.empty()) {
        result.push_back({2, chinese ? "参考文献"
                                     : (roman_headings || paper == 2 || paper == 3) ? "REFERENCES" : "References"});
        result.back().appearance = bibliography_heading;
    }
    for (auto& key : order) {
        if (skip_bibliography_order.contains(key)) {
            continue;
        }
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
    // Resolve forward links before inline lowering assigns byte offsets.
    for (auto& block : result) {
        auto start = block.text.find('\x0e');
        if (start == std::string::npos || block.component.style == NodeStyle::code) {
            continue;
        }
        std::string resolved;
        size_t cursor = 0;
        // A leading '+' means another link belongs to the same group.
        // Keep each label inside its own link and leave punctuation outside.
        auto lookup = [&](size_t pos) {
            if (pos == std::string::npos || pos + 1 >= block.text.size()) {
                throw std::runtime_error("missing section reference");
            }
            const auto first = pos + 1 + (block.text[pos + 1] == '+');
            const auto end = block.text.find('\x0f', first);
            if (end == std::string::npos || end - first > 96) {
                throw std::runtime_error("invalid section reference");
            }
            const auto key = block.text.substr(first, end - first);
            const auto it = section_refs.find(key);
            if (it == section_refs.end()) {
                throw std::runtime_error("expected a numbered section: " + key);
            }
            return std::pair{end, &it->second};
        };
        bool continued = false;
        while (start != std::string::npos) {
            const auto [end, ref] = lookup(start);
            const bool same =
                block.text[start + 1] == '+' &&
                lookup(block.text.find('\x0e', end + 1)).second->appendix == ref->appendix;
            resolved.append(block.text, cursor, start - cursor);
            if (chinese) {
                resolved += (ref->appendix ? "\u9644\u5f55 " : "\u7b2c ") + ref->number +
                            (ref->appendix ? "" : " \u8282");
            } else {
                if (!continued) {
                    resolved += ref->appendix ? (same ? "Appendices " : "Appendix ")
                                              : (same ? "Sections " : "Section ");
                }
                resolved += ref->number;
            }
            continued = same;
            cursor = end + 1;
            start = block.text.find('\x0e', cursor);
        }
        resolved.append(block.text, cursor);
        block.text = std::move(resolved);
    }
    if (paper == 1) {
        auto refs_at = std::find_if(result.begin(), result.end(), [](const Block& b) {
            return b.level == 2 && (b.text == "References" || b.text == "REFERENCES");
        });
        auto app_at = std::find_if(result.begin(), result.end(), [](const Block& b) {
            return b.level == 2 && b.text.starts_with("Appendix ");
        });
        if (refs_at != result.end() && app_at != result.end() && app_at < refs_at) {
            std::vector<Block> appendix(std::make_move_iterator(app_at),
                                        std::make_move_iterator(refs_at));
            result.erase(app_at, refs_at);
            result.insert(result.end(),
                          std::make_move_iterator(appendix.begin()),
                          std::make_move_iterator(appendix.end()));
        }
        for (auto& block : result) {
            if (block.role == Role::tableHead || block.role == Role::tableRow ||
                (block.component.style == NodeStyle::heading &&
                 block.component.command.find("table") != std::string::npos)) {
                block.appearance.columnSpan = 2;
            }
        }
        bool prompts = false;
        for (auto& block : result) {
            if (block.level == 2 && block.text.find("Prompts") != std::string::npos) {
                prompts = true;
            } else if (block.level == 2 && prompts &&
                       block.text.find("Prompts") == std::string::npos &&
                       !block.text.starts_with("Appendix ")) {
                // Later appendix sections keep the prompt listing in one column
                // until a new top-level appendix heading starts.
            }
            if (block.level == 2 && block.text.starts_with("Appendix ") &&
                block.text.find("Prompts") == std::string::npos && prompts) {
                prompts = block.text.find("Prompt") != std::string::npos;
            }
            if (prompts) {
                block.appearance.columnSpan = 2;
            }
        }
    }
    if (paper == 2) {
        for (auto& block : result) {
            if (block.component.style == NodeStyle::code || block.level == 1) {
                continue;
            }
            auto replace = [&](std::string_view from, std::string_view to) {
                size_t at = 0;
                while ((at = block.text.find(from, at)) != std::string::npos) {
                    block.text.replace(at, from.size(), to);
                    at += to.size();
                }
            };
            replace("Figures ", "Figs. ");
            replace("Figure ", "Fig. ");
        }
        bool supplement = false;
        for (auto& block : result) {
            if (block.level == 2 && block.appearance.sectionLabel == 4) {
                supplement = true;
            }
            if (supplement && block.role != Role::reference && block.level != 2) {
                block.appearance.columnSpan = 2;
            }
            if (supplement && block.level == 2 && block.text != "References" &&
                !block.text.starts_with("REFERENCES")) {
                block.appearance.columnSpan = 2;
            }
            if (block.level == 2 && (block.text == "References" || block.text == "REFERENCES")) {
                supplement = false;
            }
        }
    }
    blocks = std::move(result);
}

void run_in_paper_headings(Document& doc) {
    if (doc.blocks.empty()) {
        return;
    }
    const int paper = doc.blocks.front().appearance.paper;
    if (paper < 1 || paper > 8) {
        return;
    }
    auto& blocks = doc.blocks;
    for (size_t i = 0; i + 1 < blocks.size();) {
        auto& heading = blocks[i];
        auto& next = blocks[i + 1];
        const bool paragraph = next.level == 0 && next.role == Role::normal &&
                               next.component.command.empty() && next.image.rgb.empty() &&
                               next.component.style == NodeStyle::text;
        if (heading.level < 4 || !paragraph || !heading.formulas.empty()) {
            ++i;
            continue;
        }
        std::string title = heading.text;
        if (paper == 2 || paper == 3) {
            size_t at = 0;
            while (at < title.size() &&
                   ((title[at] >= '0' && title[at] <= '9') || title[at] == '.')) {
                ++at;
            }
            while (at < title.size() && title[at] == ' ') {
                ++at;
            }
            if (at > 0 && at < title.size()) {
                title.erase(0, at);
            }
        }
        while (!title.empty() && title.back() == ' ') {
            title.pop_back();
        }
        if (title.empty()) {
            ++i;
            continue;
        }
        if (title.back() != '.' && title.back() != '?' && title.back() != '!') {
            title.push_back('.');
        }
        const std::string prefix = title + ' ';
        const int shift = static_cast<int>(prefix.size());
        for (auto& span : next.appearance.spans) {
            span.start += shift;
            span.end += shift;
        }
        for (auto& link : next.links) {
            link.start += shift;
            link.end += shift;
        }
        next.appearance.spans.insert(next.appearance.spans.begin(),
                                     {0, static_cast<int>(title.size()),
                                      static_cast<int>(Face::italic)});
        next.text = prefix + next.text;
        next.appearance.firstIndent = 0;
        if (next.component.anchor.empty()) {
            next.component.anchor = heading.component.anchor;
        }
        blocks.erase(blocks.begin() + static_cast<std::ptrdiff_t>(i));
    }
}
} // namespace typiset
