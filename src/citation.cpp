#include <typiset/error.hpp>
#include "bibliography.hpp"
#include "bib_text.hpp"
#include "i18n.hpp"
#include <algorithm>
#include <stdexcept>
#include <unordered_set>

namespace typiset::bib {
std::string read_cite_style(std::string_view args) {
    const std::string style = trim_copy(args);
    if (style != "numeric" && style != "author-year") {
        throw Error(ErrorCode::bibliography, "Expected numeric or author-year");
    }
    return style;
}

std::string cite(const Record& record,
                 std::string_view style,
                 std::string_view key,
                 bool narrative,
                 std::string_view locale) {
    if (style != "author-year") {
        throw Error(ErrorCode::bibliography, "Unsupported citation style " + std::string(style));
    }
    if (!record.key.empty() && record.key != key) {
        throw Error(ErrorCode::bibliography, "Undefined citation " + std::string(key));
    }
    if (record.field("author").empty() || record.field("year").empty()) {
        throw Error(ErrorCode::bibliography, "Missing author or year for " + std::string(key));
    }
    const auto& names = record.family_names;
    if (names.empty()) {
        throw Error(ErrorCode::bibliography, "Missing family name for " + std::string(key));
    }
    for (const auto& name : names) {
        if (name.empty()) {
            throw Error(ErrorCode::bibliography, "Missing family name for " + std::string(key));
        }
    }
    const std::string label = i18n::author_list(locale, names);
    return narrative ? label + " (" + record.field("year") + ")"
                     : "(" + label + ", " + record.field("year") + ")";
}

std::vector<RefGroup> group_references(std::string_view text,
                                       const std::map<std::string, std::string>& labels,
                                       std::string_view locale,
                                       const std::vector<std::string>& literal_titles) {
    if (text.size() < 5 || text[0] != '[' || text[1] != '#' || text.back() != ']') {
        throw Error(ErrorCode::bibliography, "Invalid reference group " + std::string(text));
    }
    std::unordered_set<std::string> literal(literal_titles.begin(), literal_titles.end());
    std::vector<std::string> ids;
    const std::string body(text.substr(2, text.size() - 3));
    size_t start = 0;
    bool first = true;
    while (start <= body.size()) {
        size_t comma = body.find(',', start);
        std::string item = trim_copy(
            body.substr(start, comma == std::string::npos ? std::string::npos : comma - start));
        if (!first) {
            if (item.empty() || item[0] != '#') {
                throw Error(ErrorCode::bibliography,
                            "Invalid reference group " + std::string(text));
            }
            item.erase(item.begin());
        }
        if (item.empty()) {
            throw Error(ErrorCode::bibliography, "Invalid reference group " + std::string(text));
        }
        ids.push_back(item);
        first = false;
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    std::unordered_set<std::string> seen;
    std::vector<RefGroup> groups;
    auto numbered = [](const std::string& label, std::string& name, std::string& number) {
        const auto space = label.rfind(' ');
        if (space == std::string::npos || space + 1 >= label.size()) {
            return false;
        }
        number = label.substr(space + 1);
        name = label.substr(0, space);
        bool digits = false;
        int run = 0;
        for (char c : number) {
            if (c >= '0' && c <= '9') {
                if (++run > 9) {
                    return false;
                }
                digits = true;
            } else if (c == '.') {
                if (!digits || run == 0) {
                    return false;
                }
                run = 0;
                digits = false;
            } else {
                return false;
            }
        }
        return digits;
    };

    struct Item {
        std::string id, label, number, prefix, name;
        std::vector<int> parts;
        int ordinal = 0;
        bool plain = false;
    };

    std::vector<std::vector<Item>> collected;
    std::map<std::string, size_t> index;
    for (const auto& id : ids) {
        if (!seen.insert(id).second) {
            continue;
        }
        if (!labels.contains(id)) {
            throw Error(ErrorCode::bibliography, "unknown anchor " + id);
        }
        const auto& label = labels.at(id);
        std::string name;
        std::string number;
        if (!numbered(label, name, number) || literal.contains(id)) {
            collected.push_back({{id, label, {}, {}, {}, {}, 0, true}});
            continue;
        }
        Item item;
        item.id = id;
        item.label = label;
        item.number = number;
        item.name = name;
        size_t from = 0;
        for (size_t i = 0; i <= number.size(); ++i) {
            if (i == number.size() || number[i] == '.') {
                item.parts.push_back(std::stoi(number.substr(from, i - from)));
                from = i + 1;
            }
        }
        const auto dot = number.rfind('.');
        item.prefix = dot == std::string::npos ? std::string{} : number.substr(0, dot + 1);
        item.ordinal = item.parts.back();
        if (!index.contains(name)) {
            index[name] = collected.size();
            collected.push_back({});
        }
        collected[index[name]].push_back(std::move(item));
    }
    for (auto& items : collected) {
        RefGroup group;
        if (items.size() == 1 && items[0].plain) {
            group.marks.push_back({items[0].id, items[0].label, {}, {}});
            groups.push_back(std::move(group));
            continue;
        }
        if (items.size() == 1) {
            group.marks.push_back({items[0].id, items[0].label, {}, {}});
            groups.push_back(std::move(group));
            continue;
        }
        std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
            const size_t n = std::min(a.parts.size(), b.parts.size());
            for (size_t i = 0; i < n; ++i) {
                if (a.parts[i] != b.parts[i]) {
                    return a.parts[i] < b.parts[i];
                }
            }
            return a.parts.size() < b.parts.size();
        });
        for (size_t i = 0; i < items.size();) {
            size_t last = i;
            while (last + 1 < items.size() && items[last + 1].prefix == items[i].prefix &&
                   items[last + 1].ordinal == items[last].ordinal + 1) {
                ++last;
            }
            RefMark mark;
            mark.id = items[i].id;
            mark.shown =
                (i == 0 ? i18n::pluralize(locale, items[i].name) + " " : "") + items[i].number;
            if (last - i >= 2) {
                mark.range_id = items[last].id;
                mark.range_shown = items[last].number;
                i = last;
            }
            group.marks.push_back(std::move(mark));
            ++i;
        }
        groups.push_back(std::move(group));
    }
    return groups;
}
} // namespace typiset::bib
