#pragma once
#include "pdf_fonts.hpp"
#include <typiset/typiset.hpp>

namespace typiset::pdf_detail {
inline std::string metadata_text(std::string_view input) {
    // Inline equations are already vectors here. Mark their position without
    // putting the internal control byte into XML or the PDF document info.
    std::string result;
    size_t start = 0;
    for (size_t pos = 0; pos < input.size() && pos < 8192;) {
        start = pos;
        auto cp = next_utf8(input, pos);
        if (cp == 1 || cp == 0xfffe || cp == 0xffff) {
            result += "\xe2\x80\xa6";
        } else if (cp >= 32) {
            result.append(input.substr(start, pos - start));
        }
    }
    return result;
}

inline std::string xml_text(std::string_view text) {
    std::string xml;
    for (char c : text) {
        if (c == '&') {
            xml += "&amp;";
        } else if (c == '<') {
            xml += "&lt;";
        } else if (c == '>') {
            xml += "&gt;";
        } else {
            xml += c;
        }
    }
    return xml;
}

inline std::string info_text(std::string_view text) {
    std::string hex = "<FEFF";
    for (size_t i = 0; i < text.size();) {
        pdf_fonts::utf16(hex, next_utf8(text, i));
    }
    return hex + ">";
}

inline std::string emit_metadata(std::vector<std::string>& objects, const PaperMetadata& paper) {
    if (paper.title.empty()) {
        return {};
    }
    auto title = metadata_text(paper.title);
    auto subject = metadata_text(paper.summary);
    auto keywords = metadata_text(paper.keywords);
    std::string authors;
    std::string xml =
        R"(<x:xmpmeta xmlns:x="adobe:ns:meta/"><rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#"><rdf:Description rdf:about="" xmlns:dc="http://purl.org/dc/elements/1.1/" xmlns:pdf="http://ns.adobe.com/pdf/1.3/"><dc:format>application/pdf</dc:format><pdf:Producer>TyPiSet</pdf:Producer>)";
    auto alt = [&](const std::string& tag, const std::string& value) {
        if (!value.empty()) {
            xml += "<dc:" + tag + "><rdf:Alt><rdf:li xml:lang=\"x-default\">" + xml_text(value) +
                   "</rdf:li></rdf:Alt></dc:" + tag + ">";
        }
    };
    alt("title", title);
    alt("description", subject);
    if (!paper.authors.empty()) {
        xml += "<dc:creator><rdf:Seq>";
        for (auto& author : paper.authors) {
            auto name = metadata_text(author);
            if (!authors.empty()) {
                authors += "; ";
            }
            authors += name;
            xml += "<rdf:li>" + xml_text(name) + "</rdf:li>";
        }
        xml += "</rdf:Seq></dc:creator>";
    }
    if (!keywords.empty()) {
        xml += "<pdf:Keywords>" + xml_text(keywords) + "</pdf:Keywords><dc:subject><rdf:Bag>";
        // Normalize CJK punctuation only for the structured subject list.
        for (auto sep : {"\xef\xbc\x8c", "\xef\xbc\x9b", "\xe3\x80\x81"}) {
            size_t pos = 0;
            while ((pos = keywords.find(sep, pos)) != keywords.npos) {
                keywords.replace(pos++, 3, ",");
            }
        }
        size_t first = 0;
        while (first < keywords.size()) {
            auto end = keywords.find_first_of(",;", first);
            auto word = keywords.substr(first, end - first);
            auto begin = word.find_first_not_of(" ");
            if (begin != word.npos) {
                xml += "<rdf:li>" +
                       xml_text(word.substr(begin, word.find_last_not_of(" ") - begin + 1)) +
                       "</rdf:li>";
            }
            if (end == keywords.npos) {
                break;
            }
            first = end + 1;
        }
        xml += "</rdf:Bag></dc:subject>";
    }
    xml += "</rdf:Description></rdf:RDF></x:xmpmeta>";
    std::string info = "<< /Producer (TyPiSet) /Title " + info_text(title);
    if (!authors.empty()) {
        info += " /Author " + info_text(metadata_text(authors));
    }
    if (!subject.empty()) {
        info += " /Subject " + info_text(subject);
    }
    if (!keywords.empty()) {
        info += " /Keywords " + info_text(keywords);
    }
    objects.push_back(info + " >>");
    const auto entry = " /Info " + std::to_string(objects.size()) + " 0 R";
    objects.push_back("<< /Type /Metadata /Subtype /XML /Length " + std::to_string(xml.size()) +
                      " >>\nstream\n" + xml + "\nendstream");
    objects.front().insert(objects.front().rfind(">>"),
                           " /Metadata " + std::to_string(objects.size()) + " 0 R ");
    return entry;
}
} // namespace typiset::pdf_detail
