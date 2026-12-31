#include "bibliography.hpp"
#include "bib_text.hpp"
#include "utf8.hpp"
#include <array>
#include <unordered_map>
#include <algorithm>
#include <stdexcept>

namespace typiset::bib {
namespace {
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
    static const std::unordered_map<std::string, std::array<const char*, 4>> kLabels{
        {"phdthesis", {"Ph.D. thesis", "Ph.D. dissertation", "Ph.D. Dissertation", "博士学位论文"}},
        {"mastersthesis",
         {"Master's thesis", "Master's thesis", "Master's Thesis", "硕士学位论文"}},
        {"thesis", {"Thesis", "Thesis", "Thesis", "学位论文"}},
    };
    const auto found = kLabels.find(record.type);
    if (found == kLabels.end()) {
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
    auto sentence_en = [](std::string_view text) {
        return sentence(text, ".");
    };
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
            pages.empty()
                ? std::string{}
                : std::string(pages.find_first_of(",-") != std::string::npos ? "pp. " : "p. ") +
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
                                           record.field("year"),
                                           page_range}));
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
                   sentence_en(join_comma({imprint,
                                           record.field("year"),
                                           record.field("chapter").empty()
                                               ? std::string{}
                                               : "ch. " + record.field("chapter"),
                                           page_range}));
        }
        if (!degree.empty()) {
            return author + ", \"" + title + "\" " +
                   sentence_en(join_comma({degree,
                                           record.field("school"),
                                           record.field("address"),
                                           record.field("year")}));
        }
        const std::string venue =
            article ? record.field("journal")
                    : (record.field("booktitle").empty() ? std::string{}
                                                         : "in " + record.field("booktitle"));
        return author + ", \"" + title + "\" " +
               sentence_en(
                   join_comma({venue,
                               article ? std::string{} : imprint,
                               record.field("volume").empty() ? std::string{}
                                                              : "vol. " + record.field("volume"),
                               record.field("number").empty() ? std::string{}
                                                              : "no. " + record.field("number"),
                               article ? page_range : std::string{},
                               record.field("year"),
                               article ? std::string{} : page_range}));
    }
    std::string head = sentence_en(author) + " " + record.field("year") + ".";
    if (record.type == "incollection") {
        return head + " " + sentence_en(record.field("title")) + " " +
               sentence_en(join_comma({"In " + record.field("booktitle"), edition, editor})) + " " +
               sentence_en(join_comma({record.field("publisher"),
                                       record.field("address"),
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
    const std::string title = book && !edition.empty()
                                  ? record.field("title") + " (" + edition + ")"
                                  : record.field("title");
    const std::string proceedings =
        !book && !record.field("booktitle").empty() ? "In " + record.field("booktitle") : "";
    const std::string imprint = join_comma(
        {record.field("publisher"),
         record.field("address"),
         record.field("volume").empty() ? std::string{} : "Vol. " + record.field("volume")});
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

} // namespace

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
        return chinese ? std::string("编")
                       : (count == 1 ? std::string("Ed.") : std::string("Eds."));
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
        std::vector<std::string> parts{
            record.field("booktitle"), editor, record.field("publisher"), record.field("address")};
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
    const std::string kind = record.type == "software"  ? (chinese ? "软件" : "Software")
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
    for (const char* prefix : {"https://doi.org/",
                               "http://doi.org/",
                               "https://dx.doi.org/",
                               "http://dx.doi.org/",
                               "doi:"}) {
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
    const std::string archive = !record.field("archiveprefix").empty()
                                    ? record.field("archiveprefix")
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

} // namespace typiset::bib
