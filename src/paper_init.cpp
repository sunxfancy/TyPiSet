#include <typiset/error.hpp>
#include "compiler_internal.hpp"
#include "papers.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace typiset {
std::string list_paper_templates() {
    std::string result;
    for (const auto& starter : paper_source::starters) {
        const std::string_view name = starter.name;
        result += name;
        if (name == "article") {
            result += "   Single-column article with section headings";
        } else if (name == "textbook") {
            result += "  Chapters, worked examples and exercises";
        } else if (name == "ieee") {
            result += "      IEEE-style conference draft with review script";
        } else if (name == "acm") {
            result += "       ACM-style conference draft with review script";
        }
        result += "\n";
    }
    return result;
}

void init_paper(std::string_view name, const std::filesystem::path& directory) {
    using namespace paper_source;
    const auto starter = std::ranges::find(starters, name, &Starter::name);
    if (starter == std::end(starters)) {
        throw Error(ErrorCode::argument, "unknown manuscript template. Run typiset init --list");
    }
    // Exclusive new folder: never overwrite a manuscript or follow an existing
    // paper.md symlink. A failed write leaves the partial project for inspection.
    if (!std::filesystem::create_directories(directory)) {
        throw Error(ErrorCode::argument, "choose a new project directory");
    }
    auto save = [&](const char* file, std::string_view content) {
        std::ofstream out(directory / file, std::ios::binary);
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
        out.close();
    };
    save("paper.md", starter->source);
    save("paper.scss", starter->style);
    std::string guide = "# TyPiSet project (" + std::string(name) +
                        ")\n\n"
                        "Edit `paper.md` for content and `paper.scss` for layout. "
                        "Run these commands here with typiset on your PATH.\n\n"
                        "Open the printed URL and stop the preview with Ctrl+C.\n\n"
                        "```sh\ntypiset preview .\n```\n\n"
                        "Build once and export A4 and phone editions.\n\n"
                        "```sh\ntypiset build paper.md paper.typs --style paper.scss\n"
                        "typiset export paper.typs paper.pdf --target 595x842 --format pdf\n"
                        "typiset export paper.typs phone.pdf --target 280x540 --format pdf\n```\n";
    if (name == "ieee" || name == "acm") {
        save("_conference.scss", _conference_scss);
        save("review.js", review_js);
        guide +=
            "\nFor a US Letter review draft, run the following and check anonymity manually.\n\n"
            "```sh\ntypiset preview . --target 612x792 --script review.js --line-numbers "
            "page\n```\n";
    }
    save("README.md", guide);
    save("LICENSE.template", paper_source::LICENSE);
    save(".gitignore", "*.pdf\n*.typs\n");
}
} // namespace typiset
