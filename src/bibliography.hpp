#pragma once
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace typiset::bib {
struct Person {
    std::string family, given, suffix;
};

struct Record {
    std::string type, key;
    std::map<std::string, std::string> fields;
    std::string authors, editors;
    std::vector<Person> people, editor_names;
    std::vector<std::string> family_names;
    bool edited_book = false;

    std::string field(std::string_view name) const;
};

struct Reference {
    std::string key, entry, text;
};

Reference read_ref(std::string_view args);
std::vector<Record> read_bib(std::string_view source);
std::string format_bib(const Record& record, bool chinese, int mode, int style);
std::string read_cite_style(std::string_view args);
std::string cite(const Record& record,
                 std::string_view style,
                 std::string_view key,
                 bool narrative,
                 std::string_view locale);

struct RefMark {
    std::string id, shown, range_id, range_shown;
};

struct RefGroup {
    std::vector<RefMark> marks;
};

std::vector<RefGroup> group_references(std::string_view text,
                                       const std::map<std::string, std::string>& labels,
                                       std::string_view locale,
                                       const std::vector<std::string>& literal_titles);
} // namespace typiset::bib
