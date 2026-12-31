#include <typiset/error.hpp>
#include "compiler_internal.hpp"
#include "papers.hpp"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace typiset {
void init_paper(std::string_view name, const std::filesystem::path& directory) {
    using namespace paper_source;
    if (name != "ieee" && name != "acm") {
        throw Error(ErrorCode::argument, "expected ieee or acm");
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
    save("paper.md", name == "ieee" ? starters_ieee_md : starters_acm_md);
    save("paper.scss", name == "ieee" ? ieee_scss : acm_scss);
    save("_conference.scss", _conference_scss);
    save("review.js", review_js);
    save("LICENSE.template", paper_source::LICENSE);
    save(".gitignore", "*.pdf\n*.typs\n");
}
} // namespace typiset
