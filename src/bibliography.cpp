#include "bibliography.hpp"
#include "i18n.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <array>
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
    throw std::runtime_error("expected @ref key text");
}

std::string trim_copy(std::string_view text) {
    size_t start = 0, end = text.size();
    while (start < end && std::isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return std::string(text.substr(start, end - start));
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

std::string lower_copy(std::string_view text) {
    std::string out(text);
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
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
            throw std::runtime_error("Unexpected control character in field");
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
            std::string family, given;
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

std::string join_comma(const std::vector<std::string>& parts) {
    std::string text;
    for (const auto& part : parts) {
        if (part.empty()) {
            continue;
        }
        if (!text.empty()) {
            text += ", ";
        }
        text += part;
    }
    return text;
}

std::string sentence(std::string_view text, std::string_view stop) {
    if (text.empty()) {
        return {};
    }
    const char last = text.back();
    if (last == '.' || last == '!' || last == '?' || text.ends_with("。") || text.ends_with("！") ||
        text.ends_with("？")) {
        return std::string(text);
    }
    return std::string(text) + std::string(stop);
}

bool initials_token(std::string_view part) {
    if (part.size() < 2 || part.size() % 2) {
        return false;
    }
    for (size_t i = 0; i < part.size(); i += 2) {
        if (part[i] < 'A' || part[i] > 'Z' || part[i + 1] != '.') {
            return false;
        }
    }
    return true;
}

std::string initial_piece(std::string_view part) {
    if (part.empty()) {
        return {};
    }
    if (initials_token(part)) {
        return std::string(part);
    }
    size_t i = 0;
    const unsigned cp = next_utf8(part, i);
    const auto first = part.substr(0, i);
    // JS compares toLowerCase/toUpperCase; ASCII and unchanged CJK keep the source glyph.
    if (cp < 128 && std::tolower(static_cast<unsigned char>(cp)) ==
                        std::toupper(static_cast<unsigned char>(cp))) {
        return std::string(part);
    }
    return std::string(first) + ".";
}

std::string author_text(const Record& record, bool chinese, int mode) {
    if (!mode) {
        return record.field("author");
    }
    std::vector<std::string> names;
    for (const auto& person : record.people) {
        std::string given = person.given;
        if (mode == 1 && !given.empty()) {
            std::string rebuilt;
            size_t start = 0;
            auto flush_word = [&](std::string_view word) {
                std::string piece;
                size_t from = 0;
                for (size_t i = 0; i <= word.size(); ++i) {
                    if (i == word.size() || word[i] == '-') {
                        if (!piece.empty()) {
                            piece += "-";
                        }
                        piece += initial_piece(word.substr(from, i - from));
                        from = i + 1;
                    }
                }
                if (!rebuilt.empty()) {
                    rebuilt += " ";
                }
                rebuilt += piece;
            };
            for (size_t i = 0; i <= given.size(); ++i) {
                if (i == given.size() || given[i] == ' ') {
                    flush_word(given.substr(start, i - start));
                    start = i + 1;
                }
            }
            given = rebuilt;
        }
        std::string name = given.empty() ? person.family : given + " " + person.family;
        if (!person.suffix.empty()) {
            name += ", " + person.suffix;
        }
        names.push_back(std::move(name));
    }
    if (chinese) {
        std::string text;
        for (size_t i = 0; i < names.size(); ++i) {
            if (i) {
                text += "、";
            }
            text += names[i];
        }
        return text;
    }
    if (names.size() < 3) {
        std::string text;
        for (size_t i = 0; i < names.size(); ++i) {
            if (i) {
                text += " and ";
            }
            text += names[i];
        }
        return text;
    }
    std::string text;
    for (size_t i = 0; i + 1 < names.size(); ++i) {
        if (i) {
            text += ", ";
        }
        text += names[i];
    }
    return text + ", and " + names.back();
}

std::string thesis_label(const Record& record, bool chinese, int style) {
    static const std::unordered_map<std::string, std::array<const char*, 4>> labels{
        {"phdthesis", {"Ph.D. thesis", "Ph.D. dissertation", "Ph.D. Dissertation", "博士学位论文"}},
        {"mastersthesis",
         {"Master's thesis", "Master's thesis", "Master's Thesis", "硕士学位论文"}},
        {"thesis", {"Thesis", "Thesis", "Thesis", "学位论文"}},
    };
    const auto found = labels.find(record.type);
    if (found == labels.end()) {
        return {};
    }
    const auto degree = record.field("degree");
    if (!degree.empty()) {
        return degree;
    }
    return found->second[static_cast<size_t>(chinese ? 3 : style)];
}

std::string publication(const Record& record,
                        const std::string& author,
                        int style,
                        const std::string& degree,
                        const std::string& editor) {
    auto sentence_en = [](std::string_view text) { return sentence(text, "."); };
    const std::string pages = [&] {
        std::string value = record.field("pages");
        for (size_t at = 0; (at = value.find("--", at)) != std::string::npos;) {
            value.replace(at, 2, "-");
            ++at;
        }
        return value;
    }();
    std::string edition = record.field("edition");
    if (!edition.empty()) {
        const auto lower = lower_copy(edition);
        if (!(lower.size() >= 2 && (lower.ends_with("ed") || lower.ends_with("ed.")))) {
            edition += " ed.";
        }
    }
    const bool article = record.type == "article";
    const bool book = record.type == "book";
    if (style == 1) {
        const std::string page_range =
            pages.empty() ? std::string{}
                          : std::string(pages.find_first_of(",-") != std::string::npos ? "pp. "
                                                                                       : "p. ") +
                                pages;
        const std::string imprint =
            join_comma({record.field("address"), record.field("publisher")}).empty()
                ? std::string{}
                : [&] {
                      if (!record.field("address").empty() && !record.field("publisher").empty()) {
                          return record.field("address") + ": " + record.field("publisher");
                      }
                      return record.field("address").empty() ? record.field("publisher")
                                                             : record.field("address");
                  }();
        if (book) {
            return sentence_en(join_comma({author, record.field("title"), edition})) + " " +
                   sentence_en(join_comma({imprint,
                                           record.field("volume").empty()
                                               ? std::string{}
                                               : "vol. " + record.field("volume"),
                                           record.field("year"), page_range}));
        }
        std::string title = record.field("title");
        if (!title.empty() && title.back() != '!' && title.back() != '?') {
            if (title.back() == '.') {
                title.pop_back();
            }
            title += ",";
        }
        if (record.type == "incollection") {
            return author + ", \"" + title + "\" " +
                   sentence_en(join_comma({"in " + record.field("booktitle"), edition, editor})) +
                   " " +
                   sentence_en(join_comma({imprint, record.field("year"),
                                           record.field("chapter").empty()
                                               ? std::string{}
                                               : "ch. " + record.field("chapter"),
                                           page_range}));
        }
        if (!degree.empty()) {
            return author + ", \"" + title + "\" " +
                   sentence_en(join_comma(
                       {degree,
                        record.field("school"),
                        record.field("address"),
                        record.field("year")}));
        }
        const std::string venue =
            article ? record.field("journal")
                    : (record.field("booktitle").empty() ? std::string{}
                                                         : "in " + record.field("booktitle"));
        return author + ", \"" + title + "\" " +
               sentence_en(join_comma({venue, article ? std::string{} : imprint,
                                       record.field("volume").empty()
                                           ? std::string{}
                                           : "vol. " + record.field("volume"),
                                       record.field("number").empty()
                                           ? std::string{}
                                           : "no. " + record.field("number"),
                                       article ? page_range : std::string{}, record.field("year"),
                                       article ? std::string{} : page_range}));
    }
    std::string head = sentence_en(author) + " " + record.field("year") + ".";
    if (record.type == "incollection") {
        return head + " " + sentence_en(record.field("title")) + " " +
               sentence_en(join_comma({"In " + record.field("booktitle"), edition, editor})) + " " +
               sentence_en(join_comma({record.field("publisher"), record.field("address"),
                                       record.field("chapter").empty()
                                           ? std::string{}
                                           : "Chapter " + record.field("chapter"),
                                       pages}));
    }
    if (!degree.empty()) {
        return head + " " + sentence_en(record.field("title")) + " " + sentence_en(degree) + " " +
               sentence_en(join_comma({record.field("school"), record.field("address")}));
    }
    if (article) {
        std::string journal = record.field("journal");
        const std::string vn = join_comma({record.field("volume"), record.field("number")});
        if (!vn.empty()) {
            journal += (journal.empty() ? "" : " ") + vn;
        }
        return head + " " + sentence_en(record.field("title")) + " " +
               sentence_en(join_comma(
                   {journal.empty() ? std::string{} : journal + " (" + record.field("year") + ")",
                    pages}));
    }
    const std::string title =
        book && !edition.empty() ? record.field("title") + " (" + edition + ")"
                                 : record.field("title");
    const std::string proceedings =
        !book && !record.field("booktitle").empty() ? "In " + record.field("booktitle") : "";
    const std::string imprint =
        join_comma({record.field("publisher"), record.field("address"),
                    record.field("volume").empty() ? std::string{}
                                                   : "Vol. " + record.field("volume")});
    std::string text = head;
    auto append = [&](const std::string& part) {
        if (part.empty()) {
            return;
        }
        if (!text.empty()) {
            text += " ";
        }
        text += part;
    };
    append(sentence_en(title));
    if (imprint.empty() && !proceedings.empty()) {
        append(sentence_en(join_comma({proceedings, pages})));
        return text;
    }
    append(sentence_en(proceedings));
    append(sentence_en(join_comma({imprint, pages})));
    return text;
}

class Parser {
  public:
    explicit Parser(std::string_view source) : source_(source) {
        if (!source_.empty() && static_cast<unsigned char>(source_[0]) == 0xef &&
            source_.size() >= 3 &&
            static_cast<unsigned char>(source_[1]) == 0xbb &&
            static_cast<unsigned char>(source_[2]) == 0xbf) {
            pos_ = 3;
        }
        strings_ = {{"jan", "January"}, {"feb", "February"}, {"mar", "March"},
                    {"apr", "April"},   {"may", "May"},      {"jun", "June"},
                    {"jul", "July"},    {"aug", "August"},   {"sep", "September"},
                    {"oct", "October"}, {"nov", "November"}, {"dec", "December"}};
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
            static const std::unordered_set<std::string> thesis{
                "phdthesis", "mastersthesis", "thesis"};
            static const std::unordered_set<std::string> known{
                "article",     "book",     "incollection", "inproceedings", "proceedings",
                "misc",        "software", "dataset",      "online",        "techreport",
                "unpublished", "string"};
            if (!thesis.contains(type) && !known.contains(type)) {
                type = "misc";
            }
            const char end = take('{') ? '}' : take('(') ? ')' : 0;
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
                const std::string field =
                    lower_copy(token(field_char, "field name", true));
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
        throw std::runtime_error("BibTeX line " + std::to_string(line) + ": " + message);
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

    template <class Pred>
    std::string token(Pred pred, const char* what, bool first_special) {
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
            std::string authors = entry.authors, editors = entry.editors;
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
                const std::string booktitle =
                    shared.contains("booktitle") ? shared.at("booktitle")
                    : shared.contains("title")   ? shared.at("title")
                                                 : "";
                inherit("booktitle", booktitle, static_cast<int>(booktitle.size()));
                if (entry.type == "incollection") {
                    inherit("edition", shared.contains("edition") ? shared.at("edition") : "",
                            shared.contains("edition")
                                ? static_cast<int>(shared.at("edition").size())
                                : 0);
                    if (!fields.contains("editor") && shared.contains("editor") &&
                        !shared.at("editor").empty()) {
                        inherit("editor", shared.at("editor"),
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
                    inherit(field, shared.contains(field) ? shared.at(field) : "",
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
            static const std::unordered_set<std::string> thesis{
                "phdthesis", "mastersthesis", "thesis"};
            if (thesis.contains(entry.type)) {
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

std::string format_bib(const Record& record, bool chinese, int mode, int style) {
    const std::string journal =
        record.field("journal") +
        (record.field("volume").empty()
             ? std::string{}
             : " " + record.field("volume") +
                   (record.field("number").empty() ? std::string{}
                                                   : "(" + record.field("number") + ")"));
    // The JS version joins journal and volume without an extra space when journal is empty.
    std::string journal_text = record.field("journal");
    if (!record.field("volume").empty()) {
        if (!journal_text.empty()) {
            journal_text += " ";
        }
        journal_text += record.field("volume");
        if (!record.field("number").empty()) {
            journal_text += "(" + record.field("number") + ")";
        }
    }
    (void)journal;
    auto role = [&](size_t count) {
        return chinese ? std::string("编") : (count == 1 ? std::string("Ed.") : std::string("Eds."));
    };
    std::string editor;
    if (!record.editor_names.empty()) {
        Record editors = record;
        editors.people = record.editor_names;
        editors.fields["author"] = record.field("editor");
        editor = author_text(editors, chinese, mode) + (chinese ? "" : ", ") +
                 role(record.editor_names.size());
    }
    const std::string degree = thesis_label(record, chinese, style);
    std::string venue;
    if (!degree.empty()) {
        venue = join_comma({degree, record.field("school"), record.field("address")});
        if (chinese) {
            venue.clear();
            for (const auto& part : {degree, record.field("school"), record.field("address")}) {
                if (part.empty()) {
                    continue;
                }
                if (!venue.empty()) {
                    venue += "，";
                }
                venue += part;
            }
        }
    } else if (record.type == "article") {
        venue = journal_text;
    } else if (record.type == "book") {
        venue = record.field("publisher");
    } else if (record.type == "incollection") {
        std::vector<std::string> parts{record.field("booktitle"), editor, record.field("publisher"),
                                       record.field("address")};
        if (!record.field("chapter").empty()) {
            parts.push_back(chinese ? "第" + record.field("chapter") + "章"
                                    : "Chapter " + record.field("chapter"));
        }
        if (chinese) {
            for (const auto& part : parts) {
                if (part.empty()) {
                    continue;
                }
                if (!venue.empty()) {
                    venue += "，";
                }
                venue += part;
            }
        } else {
            venue = join_comma(parts);
        }
    } else if (record.type == "inproceedings") {
        venue = record.field("booktitle");
    } else if (record.type == "techreport") {
        venue = join_comma({record.field("institution"), record.field("number")});
    } else {
        venue = record.field("howpublished");
        if (venue.empty()) {
            venue = record.field("publisher");
        }
    }
    const std::string kind = record.type == "software"   ? (chinese ? "软件" : "Software")
                             : record.type == "dataset" ? (chinese ? "数据集" : "Data set")
                                                        : "";
    const std::string separator = chinese ? "，" : ", ";
    const std::string stop = chinese ? "。" : ".";
    std::string details;
    auto add_detail = [&](const std::string& part) {
        if (part.empty()) {
            return;
        }
        if (!details.empty()) {
            details += separator;
        }
        details += part;
    };
    add_detail(kind);
    if (!record.field("version").empty()) {
        add_detail((chinese ? "版本 " : "version ") + record.field("version"));
    }
    add_detail(venue);
    if (!record.field("pages").empty()) {
        std::string pages = record.field("pages");
        for (size_t at = 0; (at = pages.find("--", at)) != std::string::npos;) {
            pages.replace(at, 2, "-");
            ++at;
        }
        add_detail(pages);
    }
    std::string doi = record.field("doi");
    const std::string lower_doi = lower_copy(doi);
    for (const char* prefix : {"https://doi.org/", "http://doi.org/", "https://dx.doi.org/",
                               "http://dx.doi.org/", "doi:"}) {
        if (lower_doi.starts_with(prefix)) {
            doi = doi.substr(std::char_traits<char>::length(prefix));
            while (!doi.empty() && doi.front() == ' ') {
                doi.erase(doi.begin());
            }
            break;
        }
    }
    std::vector<std::string> links;
    if (!doi.empty()) {
        links.push_back("DOI " + doi);
    }
    const std::string archive =
        !record.field("archiveprefix").empty() ? record.field("archiveprefix")
                                               : record.field("eprinttype");
    std::string arxiv;
    if (!record.field("eprint").empty() && lower_copy(archive) == "arxiv") {
        arxiv = "https://arxiv.org/abs/" + record.field("eprint");
        // Accept the same identifiers as the JS regular expression by a conservative check.
        const std::string id = record.field("eprint");
        bool ok = false;
        if (id.size() >= 9 && id[4] == '.') {
            ok = true;
        } else if (id.find('/') != std::string::npos) {
            ok = true;
        }
        if (ok) {
            links.push_back(arxiv);
        } else {
            arxiv.clear();
        }
    }
    if (arxiv.empty() && !record.field("eprint").empty()) {
        links.push_back(archive.empty() ? record.field("eprint")
                                        : archive + " " + record.field("eprint"));
    }
    const std::string url = record.field("url");
    const std::string howpublished = record.field("howpublished");
    if (!url.empty() && url != arxiv && !(!doi.empty() && url == "https://doi.org/" + doi) &&
        (howpublished.empty() || howpublished.find(url) == std::string::npos)) {
        links.push_back(url);
    }
    std::string author = author_text(record, chinese, mode);
    if (record.edited_book) {
        author += (chinese ? "" : ", ") + role(record.people.size());
    }
    std::vector<std::string> head;
    if (style && !chinese &&
        (!degree.empty() || record.type == "article" || record.type == "inproceedings" ||
         record.type == "incollection" || record.type == "book")) {
        const std::string published = publication(record, author, style, degree, editor);
        // publication already returns a full head string with spaces.
        std::string text = published;
        auto append = [&](const std::string& part) {
            if (part.empty()) {
                return;
            }
            if (!text.empty()) {
                text += " ";
            }
            text += part;
        };
        append(sentence(record.field("note"), stop));
        for (const auto& link : links) {
            append(link);
        }
        if (!record.field("urldate").empty()) {
            append((chinese ? "（访问日期 " : "(accessed ") + record.field("urldate") +
                   (chinese ? "）" : ")"));
        }
        return text;
    }
    head.push_back(author + " (" + record.field("year") + ")" + stop);
    head.push_back(sentence(record.field("title"), stop));
    head.push_back(sentence(details, stop));
    std::string text;
    auto append = [&](const std::string& part) {
        if (part.empty()) {
            return;
        }
        if (!text.empty()) {
            text += " ";
        }
        text += part;
    };
    for (const auto& part : head) {
        append(part);
    }
    append(sentence(record.field("note"), stop));
    for (const auto& link : links) {
        append(link);
    }
    if (!record.field("urldate").empty()) {
        append((chinese ? "（" : "(") + std::string(chinese ? "访问日期 " : "accessed ") +
               record.field("urldate") + (chinese ? "）" : ")"));
    }
    return text;
}

std::string read_cite_style(std::string_view args) {
    const std::string style = trim_copy(args);
    if (style != "numeric" && style != "author-year") {
        throw std::runtime_error("Expected numeric or author-year");
    }
    return style;
}

std::string cite(const Record& record,
                 std::string_view style,
                 std::string_view key,
                 bool narrative,
                 std::string_view locale) {
    if (style != "author-year") {
        throw std::runtime_error("Unsupported citation style " + std::string(style));
    }
    if (record.key != key && !record.key.empty() && record.key != key) {
        throw std::runtime_error("Undefined citation " + std::string(key));
    }
    if (record.field("author").empty() || record.field("year").empty()) {
        throw std::runtime_error("Missing author or year for " + std::string(key));
    }
    std::vector<std::string> names = record.family_names;
    if (names.empty()) {
        throw std::runtime_error("Missing family name for " + std::string(key));
    }
    for (const auto& name : names) {
        if (name.empty()) {
            throw std::runtime_error("Missing family name for " + std::string(key));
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
        throw std::runtime_error("Invalid reference group " + std::string(text));
    }
    std::unordered_set<std::string> literal(literal_titles.begin(), literal_titles.end());
    std::vector<std::string> ids;
    const std::string body(text.substr(2, text.size() - 3));
    size_t start = 0;
    bool first = true;
    while (start <= body.size()) {
        size_t comma = body.find(',', start);
        std::string item = trim_copy(body.substr(
            start, comma == std::string::npos ? std::string::npos : comma - start));
        if (!first) {
            if (item.empty() || item[0] != '#') {
                throw std::runtime_error("Invalid reference group " + std::string(text));
            }
            item.erase(item.begin());
        }
        if (item.empty()) {
            throw std::runtime_error("Invalid reference group " + std::string(text));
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
            throw std::runtime_error("unknown anchor " + id);
        }
        const std::string label = labels.at(id);
        std::string name, number;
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
