#include <typiset/error.hpp>
#include "bibliography.hpp"
#include "bib_text.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>

namespace typiset::bib {
std::string Record::field(std::string_view name) const {
    const auto found = fields.find(std::string(name));
    return found == fields.end() ? std::string{} : found->second;
}

namespace {
[[noreturn]] void fail_ref() {
    throw Error(ErrorCode::bibliography, "expected @ref key text");
}

bool space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

std::string collapse_space(std::string_view text) {
    std::string out;
    bool gap = false;
    for (char c : text) {
        if (space(c)) {
            gap = !out.empty();
            continue;
        }
        if (gap) {
            out.push_back(' ');
            gap = false;
        }
        out.push_back(c);
    }
    return out;
}

bool bib_name_char(char c, bool first) {
    if (c >= 'a' && c <= 'z') {
        return true;
    }
    if (c >= 'A' && c <= 'Z') {
        return true;
    }
    if (first) {
        return c == '_';
    }
    return (c >= '0' && c <= '9') || c == '_' || c == '.' || c == ':' || c == '-';
}

bool key_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
           c == '.' || c == ':' || c == '-' || c == '+';
}

bool field_char(char c, bool first) {
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
        return true;
    }
    return !first && ((c >= '0' && c <= '9') || c == '_' || c == '-');
}

std::string unwrap_url_commands(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size();) {
        if (text[i] == '\\' && i + 4 <= text.size() && text.substr(i + 1, 3) == "url") {
            size_t open = i + 4;
            while (open < text.size() && space(text[open])) {
                ++open;
            }
            if (open < text.size() && text[open] == '{') {
                size_t close = open + 1;
                while (close < text.size() && text[close] != '{' && text[close] != '}') {
                    ++close;
                }
                if (close < text.size() && text[close] == '}') {
                    out.append(text.substr(open + 1, close - open - 1));
                    i = close + 1;
                    continue;
                }
            }
        }
        out.push_back(text[i++]);
    }
    return out;
}

std::string plain_text(std::string_view text) {
    const std::string unwrapped = unwrap_url_commands(text);
    std::string stripped;
    for (size_t i = 0; i < unwrapped.size(); ++i) {
        if (unwrapped[i] == '{' || unwrapped[i] == '}') {
            continue;
        }
        if (unwrapped[i] == '\\' && i + 1 < unwrapped.size()) {
            const char n = unwrapped[i + 1];
            if (n == '&' || n == '%' || n == '_' || n == '#' || n == '"') {
                stripped.push_back(n);
                ++i;
                continue;
            }
        }
        stripped.push_back(unwrapped[i]);
    }
    const std::string result = collapse_space(stripped);
    for (size_t i = 0; i < result.size();) {
        const unsigned cp = next_utf8(result, i);
        if (cp < 0x20 || (cp >= 0x7f && cp <= 0x9f) || (cp >= 0x202a && cp <= 0x202e) ||
            (cp >= 0x2066 && cp <= 0x2069)) {
            throw Error(ErrorCode::bibliography, "Unexpected control character in field");
        }
    }
    return result;
}

std::vector<std::string> split_outside(std::string_view person, char separator) {
    std::vector<std::string> parts{""};
    int level = 0;
    for (size_t i = 0; i < person.size();) {
        const size_t start = i;
        const unsigned cp = next_utf8(person, i);
        const auto piece = person.substr(start, i - start);
        if (cp == '{') {
            ++level;
        }
        if (cp == '}') {
            --level;
        }
        if (cp == static_cast<unsigned>(separator) && !level) {
            parts.push_back("");
        } else {
            parts.back().append(piece);
        }
    }
    return parts;
}

unsigned first_cp(std::string_view text) {
    size_t i = 0;
    return text.empty() ? 0 : next_utf8(text, i);
}

bool ascii_lower_start(std::string_view text) {
    const unsigned cp = first_cp(text);
    return cp >= 'a' && cp <= 'z';
}

std::vector<Person> parse_names(std::string_view raw, const auto& fail) {
    std::vector<Person> result;
    size_t from = 0;
    int depth = 0;
    auto add = [&](size_t end) {
        const std::string person = trim_copy(raw.substr(from, end - from));
        const std::string name = plain_text(person);
        if (name.empty()) {
            from = end;
            while (from < raw.size() && (raw[from] == ' ' || raw[from] == '\t')) {
                ++from;
            }
            return;
        }
        const auto fields = split_outside(person, ',');
        if (fields.size() > 3) {
            fail("Invalid author name");
        }
        for (const auto& field : fields) {
            if (plain_text(field).empty()) {
                fail("Invalid author name");
            }
        }
        Person parsed;
        if (fields.size() > 1) {
            parsed.family = plain_text(fields[0]);
            parsed.given = plain_text(fields.back());
            if (fields.size() == 3) {
                parsed.suffix = plain_text(fields[1]);
            }
        } else {
            const auto parts = split_outside(person, ' ');
            size_t split = parts.empty() ? 0 : parts.size() - 1;
            for (size_t i = 0; i < split; ++i) {
                if (ascii_lower_start(parts[i])) {
                    split = i;
                    break;
                }
            }
            std::string family;
            std::string given;
            for (size_t i = split; i < parts.size(); ++i) {
                if (!family.empty()) {
                    family += ' ';
                }
                family += parts[i];
            }
            for (size_t i = 0; i < split; ++i) {
                if (!given.empty()) {
                    given += ' ';
                }
                given += parts[i];
            }
            parsed.family = plain_text(family);
            parsed.given = plain_text(given);
        }
        if (parsed.family.empty()) {
            fail("Missing family name");
        }
        result.push_back(std::move(parsed));
    };
    for (size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\') {
            ++i;
        } else if (raw[i] == '{') {
            ++depth;
        } else if (raw[i] == '}') {
            --depth;
        } else if (!depth && i + 5 <= raw.size() && lower_copy(raw.substr(i, 5)) == " and ") {
            add(i);
            from = i + 5;
            i += 3;
        }
    }
    add(raw.size());
    return result;
}

std::string year_from_date(std::string_view date) {
    if (date.size() >= 4 && date[0] >= '0' && date[0] <= '9') {
        bool ok = true;
        for (int i = 0; i < 4; ++i) {
            ok = ok && date[static_cast<size_t>(i)] >= '0' && date[static_cast<size_t>(i)] <= '9';
        }
        if (!ok) {
            return {};
        }
        if (date.size() == 4) {
            return std::string(date);
        }
        if (date.size() >= 7 && date[4] == '-' && date[5] >= '0' && date[6] >= '0') {
            if (date.size() == 7) {
                return std::string(date.substr(0, 4));
            }
            if (date.size() == 10 && date[7] == '-') {
                return std::string(date.substr(0, 4));
            }
        }
    }
    return {};
}

class Parser {
  public:
    explicit Parser(std::string_view source) : source_(source) {
        if (!source_.empty() && static_cast<unsigned char>(source_[0]) == 0xef &&
            source_.size() >= 3 && static_cast<unsigned char>(source_[1]) == 0xbb &&
            static_cast<unsigned char>(source_[2]) == 0xbf) {
            pos_ = 3;
        }
        strings_ = {{"jan", "January"},
                    {"feb", "February"},
                    {"mar", "March"},
                    {"apr", "April"},
                    {"may", "May"},
                    {"jun", "June"},
                    {"jul", "July"},
                    {"aug", "August"},
                    {"sep", "September"},
                    {"oct", "October"},
                    {"nov", "November"},
                    {"dec", "December"}};
    }

    std::vector<Record> parse() {
        std::unordered_set<std::string> declared_strings;
        spaces();
        while (pos_ < source_.size()) {
            if (source_[pos_] != '@') {
                const auto next = source_.find('@', pos_);
                if (next == std::string_view::npos) {
                    break;
                }
                pos_ = next;
            }
            expect('@');
            std::string type = lower_copy(token(bib_name_char, "entry type", true));
            static const std::unordered_set<std::string> kThesis{
                "phdthesis", "mastersthesis", "thesis"};
            static const std::unordered_set<std::string> kNown{"article",
                                                               "book",
                                                               "incollection",
                                                               "inproceedings",
                                                               "proceedings",
                                                               "misc",
                                                               "software",
                                                               "dataset",
                                                               "online",
                                                               "techreport",
                                                               "unpublished",
                                                               "string"};
            if (!kThesis.contains(type) && !kNown.contains(type)) {
                type = "misc";
            }
            const char end = take('{') ? '}' : take('(') ? ')' : '\0';
            if (!end) {
                fail("Expected { or (");
            }
            if (type == "string") {
                const std::string name = lower_copy(token(bib_name_char, "string name", true));
                expect('=');
                const std::string expanded = value();
                if (!declared_strings.insert(name).second) {
                    fail("Duplicate string " + name);
                }
                strings_[name] = expanded;
                take(',');
                expect(end);
                spaces();
                continue;
            }
            const std::string key =
                token([](char c, bool) { return key_char(c); }, "citation key", false);
            if (key.size() > 92) {
                fail("Citation key too long");
            }
            const bool duplicate = entries_.contains(key);
            const size_t location = pos_;
            expect(',');
            Entry entry;
            entry.type = type;
            entry.location = location;
            while (!take(end)) {
                const std::string field = lower_copy(token(field_char, "field name", true));
                expect('=');
                const std::string raw = value();
                if (entry.fields.contains(field)) {
                    if (!take(',')) {
                        expect(end);
                        break;
                    }
                    continue;
                }
                if (field == "author") {
                    entry.authors = collapse_space(raw);
                }
                if (field == "editor") {
                    entry.editors = collapse_space(raw);
                }
                entry.fields[field] = plain_text(raw);
                if (!take(',')) {
                    expect(end);
                    break;
                }
            }
            if (!duplicate) {
                entries_[key] = std::move(entry);
                order_.push_back(key);
            }
            spaces();
        }
        return finish();
    }

  private:
    struct Entry {
        std::string type, authors, editors;
        std::map<std::string, std::string> fields;
        size_t location = 0;
    };

    std::string_view source_;
    size_t pos_ = 0;
    int remaining_ = 16 * 1024 * 1024;
    std::unordered_map<std::string, std::string> strings_;
    std::map<std::string, Entry> entries_;
    std::vector<std::string> order_;

    [[noreturn]] void fail(const std::string& message) const {
        int line = 1;
        for (size_t i = 0; i < pos_ && i < source_.size(); ++i) {
            if (source_[i] == '\n') {
                ++line;
            }
        }
        throw Error(ErrorCode::bibliography,
                    message,
                    {.source = "BibTeX", .line = static_cast<size_t>(line)});
    }

    void spaces() {
        while (pos_ < source_.size()) {
            if (source_[pos_] == '%') {
                while (pos_ < source_.size() && source_[pos_] != '\n') {
                    ++pos_;
                }
            } else if (space(source_[pos_])) {
                ++pos_;
            } else {
                break;
            }
        }
    }

    bool take(char ch) {
        spaces();
        if (pos_ >= source_.size() || source_[pos_] != ch) {
            return false;
        }
        ++pos_;
        return true;
    }

    void expect(char ch) {
        if (!take(ch)) {
            fail(std::string("Expected ") + ch);
        }
    }

    template <class Pred> std::string token(Pred pred, const char* what, bool first_special) {
        spaces();
        const size_t start = pos_;
        bool first = true;
        while (pos_ < source_.size() && pred(source_[pos_], first_special ? first : false)) {
            ++pos_;
            first = false;
        }
        if (pos_ == start) {
            fail(std::string("Expected ") + what);
        }
        return std::string(source_.substr(start, pos_ - start));
    }

    std::string value() {
        std::string joined;
        int parts = 0;
        do {
            const std::string part = atom();
            remaining_ -= static_cast<int>(part.size());
            if (remaining_ < 0) {
                fail("Expanded bibliography too large");
            }
            if (++parts >= 4096) {
                fail("Too many concatenated values");
            }
            joined += part;
        } while (take('#'));
        return joined;
    }

    std::string atom() {
        spaces();
        if (pos_ >= source_.size()) {
            fail("Expected string name");
        }
        const char open = source_[pos_];
        if (open != '{' && open != '"') {
            if (open >= '0' && open <= '9') {
                const size_t start = pos_;
                while (pos_ < source_.size() && source_[pos_] >= '0' && source_[pos_] <= '9') {
                    ++pos_;
                }
                return std::string(source_.substr(start, pos_ - start));
            }
            const std::string name = lower_copy(token(bib_name_char, "string name", true));
            if (!strings_.contains(name)) {
                fail("Undefined string " + name);
            }
            return strings_[name];
        }
        const char end = open == '{' ? '}' : '"';
        int depth = 0;
        const size_t start = ++pos_;
        while (pos_ < source_.size()) {
            const char ch = source_[pos_++];
            if (ch == '\\') {
                if (pos_ < source_.size()) {
                    ++pos_;
                }
            } else if (depth == 0 && ch == end) {
                return std::string(source_.substr(start, pos_ - 1 - start));
            } else if (ch == '{') {
                ++depth;
            } else if (ch == '}' && --depth < 0) {
                fail("Unmatched closing brace");
            }
        }
        fail("Unclosed field");
    }

    std::vector<Record> finish() {
        std::vector<Record> records;
        for (const auto& key : order_) {
            auto entry = entries_.at(key);
            pos_ = entry.location;
            auto& fields = entry.fields;
            std::string authors = entry.authors;
            std::string editors = entry.editors;
            if (fields.contains("crossref")) {
                const std::string expected = entry.type == "incollection" ? "book" : "proceedings";
                if (entry.type != "inproceedings" && entry.type != "incollection") {
                    fail("Unexpected crossref in " + key);
                }
                const auto parent = entries_.find(fields["crossref"]);
                if (parent == entries_.end() || parent->second.type != expected) {
                    fail("Expected " + expected + " " + fields["crossref"] + " for " + key);
                }
                const auto& shared = parent->second.fields;
                auto inherit = [&](const std::string& field, const std::string& value, int cost) {
                    if (fields.contains(field) || value.empty()) {
                        return;
                    }
                    remaining_ -= cost;
                    if (remaining_ < 0) {
                        fail("Expanded bibliography too large");
                    }
                    fields[field] = value;
                };
                const std::string booktitle = shared.contains("booktitle") ? shared.at("booktitle")
                                              : shared.contains("title")   ? shared.at("title")
                                                                           : "";
                inherit("booktitle", booktitle, static_cast<int>(booktitle.size()));
                if (entry.type == "incollection") {
                    inherit("edition",
                            shared.contains("edition") ? shared.at("edition") : "",
                            shared.contains("edition")
                                ? static_cast<int>(shared.at("edition").size())
                                : 0);
                    if (!fields.contains("editor") && shared.contains("editor") &&
                        !shared.at("editor").empty()) {
                        inherit("editor",
                                shared.at("editor"),
                                static_cast<int>(parent->second.editors.size()));
                        editors = parent->second.editors;
                    }
                }
                if (!fields.contains("date") || fields["date"].empty()) {
                    const std::string year =
                        shared.contains("year")
                            ? shared.at("year")
                            : year_from_date(shared.contains("date") ? shared.at("date") : "");
                    inherit("year", year, static_cast<int>(year.size()));
                }
                for (const char* field :
                     {"publisher", "address", "volume", "number", "series", "month"}) {
                    inherit(field,
                            shared.contains(field) ? shared.at(field) : "",
                            shared.contains(field) ? static_cast<int>(shared.at(field).size()) : 0);
                }
            }
            if (entry.type == "proceedings") {
                if ((!fields.contains("title") || fields["title"].empty()) &&
                    (!fields.contains("booktitle") || fields["booktitle"].empty())) {
                    fail("Missing proceedings title in " + key);
                }
                if (fields.contains("year") && !fields["year"].empty()) {
                    const auto& year = fields["year"];
                    if (year.size() != 4) {
                        fail("Expected four-digit year in " + key);
                    }
                    for (char c : year) {
                        if (c < '0' || c > '9') {
                            fail("Expected four-digit year in " + key);
                        }
                    }
                }
                continue;
            }
            if (entry.type == "incollection" &&
                (!fields.contains("booktitle") || fields["booktitle"].empty())) {
                fail("Missing booktitle in " + key);
            }
            const bool edited_book = entry.type == "book" &&
                                     (!fields.contains("author") || fields["author"].empty()) &&
                                     fields.contains("editor") && !fields["editor"].empty();
            if (edited_book) {
                fields["author"] = fields["editor"];
                authors = editors;
            }
            if ((!fields.contains("author") || fields["author"].empty()) &&
                fields.contains("organization") && !fields["organization"].empty()) {
                fields["author"] = fields["organization"];
                authors = "{" + fields["organization"] + "}";
            }
            if ((!fields.contains("year") || fields["year"].empty()) && fields.contains("date")) {
                const auto year = year_from_date(fields["date"]);
                if (!year.empty()) {
                    fields["year"] = year;
                }
            }
            if (!fields.contains("author") || fields["author"].empty()) {
                if (fields.contains("editor") && !fields["editor"].empty()) {
                    fields["author"] = fields["editor"];
                    authors = editors;
                } else if (fields.contains("holder") && !fields["holder"].empty()) {
                    fields["author"] = fields["holder"];
                    authors = "{" + fields["holder"] + "}";
                } else if (fields.contains("title") && !fields["title"].empty()) {
                    fields["author"] = fields["title"];
                    authors = "{" + fields["title"] + "}";
                } else {
                    fields["author"] = key;
                    authors = "{" + key + "}";
                }
            }
            if (!fields.contains("year") || fields["year"].empty()) {
                fields["year"] = "n.d.";
            }
            if (!fields.contains("title") || fields["title"].empty()) {
                fields["title"] = key;
            }
            for (const char* required : {"author", "title", "year"}) {
                if (!fields.contains(required) || fields[required].empty()) {
                    fail(std::string("Missing ") + required + " in " + key);
                }
            }
            if (fields["year"] != "n.d.") {
                std::string digits;
                for (char c : fields["year"]) {
                    if (c >= '0' && c <= '9') {
                        digits.push_back(c);
                    }
                }
                fields["year"] = digits.size() >= 4 ? digits.substr(0, 4) : "n.d.";
            }
            static const std::unordered_set<std::string> kThesis{
                "phdthesis", "mastersthesis", "thesis"};
            if (kThesis.contains(entry.type)) {
                if (!fields.contains("school") || fields["school"].empty()) {
                    fields["school"] = fields.contains("institution") ? fields["institution"] : "";
                }
                if (fields["school"].empty()) {
                    fail("Missing school or institution in " + key);
                }
                if (!fields.contains("address") || fields["address"].empty()) {
                    fields["address"] = fields.contains("location") ? fields["location"] : "";
                }
                fields["degree"] = fields.contains("type") ? fields["type"] : "";
            }
            Record record;
            record.type = entry.type;
            record.key = key;
            record.fields = fields;
            record.authors = authors;
            record.editors = editors;
            record.edited_book = edited_book;
            record.people =
                parse_names(authors, [&](const std::string& message) { fail(message); });
            if (entry.type == "incollection" && fields.contains("editor") &&
                !fields["editor"].empty()) {
                record.editor_names =
                    parse_names(editors, [&](const std::string& message) { fail(message); });
            }
            for (const auto& person : record.people) {
                record.family_names.push_back(person.family);
            }
            records.push_back(std::move(record));
        }
        return records;
    }
};
} // namespace

Reference read_ref(std::string_view args) {
    const std::string text = trim_copy(args);
    size_t split = 0;
    while (split < text.size() && !space(text[split])) {
        ++split;
    }
    if (!split || split == text.size()) {
        fail_ref();
    }
    size_t body = split;
    while (body < text.size() && (text[body] == ' ' || text[body] == '\t')) {
        ++body;
    }
    if (body == text.size()) {
        fail_ref();
    }
    Reference ref;
    ref.key = text.substr(0, split);
    ref.entry = text.substr(body);
    while (!ref.entry.empty() && (ref.entry.back() == ' ' || ref.entry.back() == '\t')) {
        ref.entry.pop_back();
    }
    ref.text = "@ref " + ref.key + " " + ref.entry;
    return ref;
}

std::vector<Record> read_bib(std::string_view source) {
    return Parser(source).parse();
}

} // namespace typiset::bib
