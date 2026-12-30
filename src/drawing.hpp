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
    int frameL = 0, frameT = 0, frameR = 0, frameB = 0;
    bool hasFrame = false;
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
        std::vector<int> dims;
        for (int value = 0; header >> value;) {
            dims.push_back(value);
        }
        if (dims.size() == 2) {
            width = dims[0];
            height = dims[1];
        } else if (dims.size() == 6) {
            width = dims[0];
            height = dims[1];
            frameL = dims[2];
            frameT = dims[3];
            frameR = dims[4];
            frameB = dims[5];
            hasFrame = true;
        } else {
            bad();
        }
        if (width < 1 || height < 1 || width > 2000 || height > 2000) {
            bad();
        }
        if (hasFrame && (frameL < 0 || frameT < 0 || frameR <= frameL || frameB <= frameT ||
                         frameR > width || frameB > height)) {
            bad();
        }
        while (std::getline(stream, token, '|')) {
            std::istringstream line(token);
            std::string extra;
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
            } else if (op == "rgbfill" || op == "rgbline") {
                if (!(line >> v) || v < 0 || v > height || !std::getline(line >> std::ws, label)) {
                    bad();
                }
                const auto comma = label.find(',');
                const auto comma2 = label.find(',', comma == std::string::npos ? 0 : comma + 1);
                if (comma == std::string::npos || comma2 == std::string::npos || label.find(',', comma2 + 1) !=
                                                                                  std::string::npos) {
                    bad();
                }
                const size_t channels[] = {0, comma + 1, comma2 + 1};
                for (size_t at : channels) {
                    const size_t end = at == 0 ? comma : (at == comma + 1 ? comma2 : label.size());
                    const int channel = std::stoi(label.substr(at, end - at));
                    if (channel < 0 || channel > 255) {
                        bad();
                    }
                }
            } else {
                if (op != "line" && op != "grid" && op != "arrow" && op != "fill" && op != "box" &&
                    op != "diamond" && op != "circle") {
                    bad();
                }
                if (!(line >> v) || line >> extra || u < 0 || u > width || v < 0 || v > height) {
                    bad();
                }
                if (op == "arrow" && (x != u || v <= y)) {
                    bad();
                }
                if (op == "circle" && (u <= x || v <= y || (u - x) > width || (v - y) > height)) {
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
