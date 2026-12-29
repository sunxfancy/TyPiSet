#pragma once
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace typiset {
struct Drawing {
    struct Item {
        std::string op;
        int x, y, u, v;
        std::string label;
    };

    int width = 0, height = 0;
    std::vector<Item> items;

    explicit Drawing(const std::string& data) {
        auto bad = []() {
            throw std::runtime_error("invalid vector drawing");
        };
        if (data.size() > 65536) {
            bad();
        }
        std::istringstream stream(data);
        std::string token;
        std::getline(stream, token, '|');
        std::istringstream header(token);
        std::string extra;
        if (!(header >> width >> height) || header >> extra || width < 1 || height < 1 ||
            width > 2000 || height > 2000) {
            bad();
        }
        while (std::getline(stream, token, '|')) {
            std::istringstream line(token);
            Item item{};
            auto& [op, x, y, u, v, label] = item;
            if (items.size() >= 512 || !(line >> op >> x >> y >> u) || x < 0 || x > width ||
                y < 0 || y > height) {
                bad();
            }
            if (op == "text") {
                if (u < 1 || u > width || !std::getline(line >> std::ws, label) ||
                    label.size() > 128) {
                    bad();
                }
            } else {
                if (op != "line" && op != "grid" && op != "arrow" && op != "fill" && op != "box" &&
                    op != "diamond") {
                    bad();
                }
                if (!(line >> v) || line >> extra || u < 0 || u > width || v < 0 || v > height) {
                    bad();
                }
                if (op == "arrow" && (x != u || v <= y)) {
                    bad();
                }
            }
            items.push_back(std::move(item));
        }
        if (items.empty()) {
            bad();
        }
    }
};
} // namespace typiset
