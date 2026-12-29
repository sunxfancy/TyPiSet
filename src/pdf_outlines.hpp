#pragma once
#include "pdf_fonts.hpp"
#include <array>

namespace typiset::pdf_detail {
// Outlines belong to a whole-document export. Build the tree after pagination
// so a wrapped heading points at its first line in the final column.
class Outlines {
    struct Entry {
        std::string title, dest;
        size_t parent = 0, first = 0, last = 0, previous = 0, next = 0, descendants = 0;
    };

    std::vector<Entry> entries{Entry{}};
    std::array<size_t, 7> levels{};

  public:
    void add(unsigned level, std::string_view title, const std::string& destination) {
        if (level < 1 || level >= levels.size()) {
            throw std::runtime_error("invalid bookmark level");
        }
        size_t id = entries.size();
        std::fill(levels.begin() + level, levels.end(), 0);
        size_t parent = 0;
        for (unsigned i = level; i > 1 && !parent; --i) {
            parent = levels[i - 1];
        }
        levels[level] = id;
        std::string hex = "<FEFF";
        bool space = false;
        for (size_t at = 0; at < title.size();) {
            unsigned cp = next_utf8(title, at);
            if (cp == 1) {
                cp = 0x2026;
            }
            if (cp <= 32) {
                space = hex.size() > 5;
                continue;
            }
            if (space) {
                pdf_fonts::utf16(hex, 32);
            }
            space = false;
            pdf_fonts::utf16(hex, cp);
        }
        hex += '>';
        const size_t prev = entries[parent].last;
        entries.push_back({std::move(hex), destination, parent, 0, 0, prev});
        if (prev) {
            entries[prev].next = id;
        } else {
            entries[parent].first = id;
        }
        entries[parent].last = id;
        for (auto p = parent; p; p = entries[p].parent) {
            ++entries[p].descendants;
        }
        ++entries.front().descendants;
    }

    void emit(std::vector<std::string>& objects) const {
        if (entries.size() == 1) {
            return;
        }
        const size_t base = objects.size() + 1;
        auto ref = [base](size_t i) {
            return std::to_string(base + i) + " 0 R";
        };
        objects[0] = "<< /Type /Catalog /Pages 2 0 R /Outlines " + ref(0) + " >>";
        for (size_t i = 0; i < entries.size(); ++i) {
            const auto& e = entries[i];
            std::string s =
                i ? "<< /Title " + e.title + " /Parent " + ref(e.parent) + " /Dest " + e.dest
                  : "<< /Type /Outlines";
            if (e.first) {
                s += " /First " + ref(e.first) + " /Last " + ref(e.last) + " /Count " +
                     std::to_string(e.descendants);
            }
            if (e.previous) {
                s += " /Prev " + ref(e.previous);
            }
            if (e.next) {
                s += " /Next " + ref(e.next);
            }
            objects.push_back(s + " >>");
        }
    }
};
} // namespace typiset::pdf_detail
