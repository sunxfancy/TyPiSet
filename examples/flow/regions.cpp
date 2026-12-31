#include <typiset/book.hpp>
#include <typiset/flow.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace typiset;
constexpr int kInk = 0x163c4a;
constexpr int kAccent = 0xa64324;
constexpr int kDiagramWidth = 98;
constexpr int kDiagramHeight = 88;

Raster page_diagram() {
    Raster image{kDiagramWidth, kDiagramHeight, {}};
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            int color = kInk;
            if (x >= 12 && x < 86 && y >= 12 && y < 27) {
                color = 0xe8f2ed;
            }
            if (y >= 33 && y < 76) {
                if (x >= 12 && x < 45 && y < 49) {
                    color = 0xe57340;
                }
                if (x >= 12 && x < 45 && y >= 54) {
                    color = 0xe8f2ed;
                }
                if (x >= 53 && x < 86) {
                    color = 0xe8f2ed;
                }
            }
            for (int shift : {16, 8, 0}) {
                image.rgb += char((color >> shift) & 255);
            }
        }
    }
    return image;
}

void decorate(flow::Composition& result) {
    auto& layout = result.layout;
    unsigned number = 0;
    for (auto& page : layout.pages) {
        auto label = [&](int x, int y, int size, std::string text, int color) {
            Line line{x, y, size, std::move(text)};
            line.color = color;
            page.push_back(std::move(line));
        };
        for (size_t i = 0; i < page.size(); ++i) {
            auto& fragment = result.fragments[number][i];
            page[i].color = fragment.story      ? (fragment.occurrence ? kInk : kAccent)
                            : page[i].size > 11 ? kInk
                                                : 0x253340;
        }
        label(42, 32, 9, "T Y P I S E T   /   FLOW", kAccent);
        label(548, 32, 9, "FIELD NOTES 01", kInk);
        label(42, 574, 8, "01   /   LINKED REGIONS", kInk);
        label(615, 574, 8, std::to_string(++number), kAccent);
        Line shape{438, 245, 1, ""};
        shape.runs.push_back({0,
                              1,
                              "0.09 0.24 0.29 rg 53 0 m 53 29 29 53 0 53 c -29 53 -53 29 -53 0 c "
                              "-53 -29 -29 -53 0 -53 c 29 -53 53 -29 53 0 c f "
                              "0.90 0.45 0.25 rg 0 42 m 42 0 l 0 -42 l -42 0 l h f "
                              "0.91 0.95 0.93 rg 0 26 m 26 0 l 0 -26 l -26 0 l h f"});
        page.push_back(std::move(shape));
    }
}
} // namespace

int main(int argc, char** argv) try {
    using namespace typiset;
    if (argc != 3) {
        throw std::runtime_error("usage: typiset_flow_example input.typs output.pdf");
    }
    if (std::filesystem::exists(argv[2]) && std::filesystem::equivalent(argv[1], argv[2])) {
        throw std::runtime_error("refusing to overwrite input");
    }
    const LogicalView view(BookReader(argv[1]).document());
    auto frames = flow::columns({{42, 160, 436, 358}, {}}, 2, 22);
    frames.back().exclude_ellipse({375, 182, 126, 126});
    frames.insert(frames.begin(), flow::Region{{42, 58, 436, 86}, {}});
    flow::Story main{view, std::move(frames), 11};
    // A miniature page diagram is a real anchored raster, not an absolute overlay.
    main.floats.push_back({std::min<size_t>(3, view.size() - 1),
                           page_diagram(),
                           kDiagramWidth,
                           kDiagramHeight,
                           flow::Side::left,
                           6});
    Document note;
    note.blocks = {{0, "01 / ANCHOR"},
                   {0,
                    "This note follows the opening of its paragraph, even when the text moves to "
                    "another page."}};
    flow::Story margin{LogicalView(std::move(note)),
                       {{{520, 58, 108, 488}, {}}},
                       9,
                       flow::Anchor{0, std::min<size_t>(3, view.size() - 1)}};
    const flow::Story stories[] = {std::move(main), std::move(margin)};
    auto result = flow::compose({670, 600}, stories);
    decorate(result);
    const auto bytes = pdf(result.layout);
    std::ofstream out(argv[2], std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    return 0;
} catch (const std::exception& e) {

    std::cerr << e.what() << '\n';
    return 1;
}
