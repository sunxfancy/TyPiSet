#include <filesystem>
#include <fstream>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <typiset/book.hpp>
#include <typiset/typiset.hpp>

using namespace typiset;
namespace fs = std::filesystem;

static int failures = 0;

static void expect(bool ok, const std::string& message) {
    if (!ok) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

static bool rejects(auto&& fn) {
    try {
        fn();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

static fs::path write_sheet(const std::string& name, const std::string& css) {
    auto path = fs::temp_directory_path() / name;
    std::ofstream out(path);
    out << css;
    return path;
}

int main() {
    try {
        auto paper = compile(std::string("@page 595 842 42 2 10\n# Title\nBody text for paper.\n"));
        expect(!paper.blocks.empty(), "paper manuscript still compiles");
        auto paper_layout = layout(decode(encode(paper)), {595, 842});
        bool body_margin = false;
        for (const auto& line : paper_layout.pages.front()) {
            if (line.text.find("Body text") != std::string::npos && line.x == 42) {
                body_margin = true;
            }
        }
        expect(body_margin, "classic @page margin stays 42pt");

        auto chinese = compile("@article zh-CN\n# Title\nBody paragraph.\n");
        expect(chinese.article, "chinese article still compiles");

        auto article = compile("@article\n@page 595 842 48 2 11\n# Title\nIntro paragraph.\n");
        expect(article.article, "article manuscript still compiles");

        auto geometry = compile_styles(write_sheet("cov-geometry.scss", R"(
            @page {
              size: a4paper landscape;
              margin-left: 20mm;
              textwidth: 160mm;
              column-count: 1;
              font-size: 11pt;
              includehead: true;
              showframe: true;
              pagecolor: #f7f1e3;
              lang: de;
            }
            @page {
              size: b5;
              margin: 15mm;
              column-count: 1;
              font-size: 10pt;
              centering: true;
            }
        )"));
        auto geo_doc = compile("# Geometry\nBody of the page.\n", "", geometry);
        expect(geo_doc.profiles.size() == 2, "two completed page profiles");
        expect(geo_doc.profiles[0].target.width > geo_doc.profiles[0].target.height,
               "a4paper landscape swaps axes");
        auto geo_layout = layout(geo_doc, geo_doc.profiles[0].target);
        const auto geo_pdf = pdf(geo_layout);
        expect(geo_pdf.find("re S") != std::string::npos || geo_pdf.find("0.8 0.1 0.1") != std::string::npos,
               "showframe draws a page frame");
        expect(geo_pdf.find(" re f") != std::string::npos, "page colour fills the media box");

        auto mid = compile("# Title\nFirst page text that is long enough to wrap.\n"
                           "@page 595 842 30 1 11\n"
                           "Second region after the mid-document page change.\n");
        auto mid_layout = layout(mid, {595, 842});
        expect(mid_layout.pages.size() >= 2, "mid-document @page starts a new page");

        auto xml_geo = compile("# Title\nBefore.\n\n"
                               "<geometry margin-left=\"36\" margin-right=\"48\">.</geometry>\n\n"
                               "After the independent margins.\n");
        expect(xml_geo.blocks.size() >= 3, "geometry directive is stored");

        auto colour = compile_styles(write_sheet("cov-colour.scss", R"(
            @page { size: letter; margin: 54pt; column-count: 1; font-size: 11pt; }
            @color brand #1a5276;
            document { color: brand; background-color: mix(yellow,white,40); typiset-page-color: gray(0.95); }
            h1 { color: cmyk(1,0,0,0); }
            p { color: mix(blue,white,50); background: mix(red,white,20); }
        )"));
        auto colour_doc =
            compile("# Colour\nA tinted paragraph.\n\n| A | B |\n| --- | --- |\n| 1 | 2 |\n", "",
                    colour);
        expect(!colour_doc.blocks.empty(), "stylesheet colour definitions resolve");
        auto colour_layout = layout(colour_doc, {612, 792});
        expect(!pdf(colour_layout).empty(), "coloured document exports PDF");
        bool boxed = false;
        for (const auto& line : colour_layout.pages.front()) {
            for (const auto& child_run : line.runs) {
                if (child_run.scale != 0 && child_run.content.find(" re f") != std::string::npos &&
                    child_run.content.find('q') == std::string::npos) {
                    boxed = true;
                }
            }
        }
        expect(boxed, "paragraph background uses allowed fill operators");
        auto colour_ir = compile_ir("# Colour\nA tinted paragraph.\n", "", colour);
        auto colour_lowered = lower_ir(colour_ir);
        expect(!encode_book(colour_ir, colour_lowered, {{612, 792}}).empty(),
               "paragraph backgrounds survive book export");
        auto hex = compile_styles(write_sheet("cov-hexbox.scss", R"(
            @page { size: letter; margin: 54pt; column-count: 1; font-size: 11pt; }
            p { background-color: #fff3bf; }
        )"));
        auto hex_ir = compile_ir("# Title\nA paragraph that should sit on a coloured box.\n", "", hex);
        expect(!encode_book(hex_ir, lower_ir(hex_ir), {{612, 792}}).empty(),
               "hex paragraph background exports");

        auto babel = compile_styles(write_sheet("cov-babel.scss", R"(
            @page { size: letter; margin: 54pt; column-count: 1; font-size: 11pt; lang: de; }
            document { hyphens: auto; typiset-locale: de; }
        )"));
        auto german = compile("# Titel\n\n"
                              "<p lang=\"de\">Die Datenverarbeitung in diesem Abschnitt bleibt lesbar.</p>\n\n"
                              "<date>2026-04-03</date>\n\n"
                              "<p lang=\"fr\">Bonjour le monde.</p>\n",
                              "", babel);
        bool saw_date = false, saw_switch = false;
        for (const auto& block : german.blocks) {
            if (block.text.find("April") != std::string::npos) {
                saw_date = true;
            }
            if (block.text.find("Bonjour") != std::string::npos) {
                saw_switch = true;
            }
        }
        expect(saw_date, "German date localization");
        expect(saw_switch, "language switch keeps the French paragraph");
        expect(!rejects([&] { compile("# Title\nHello.\n", "", babel); }),
               "BCP-like locale tags compile");
        expect(rejects([&] { compile("@article de\n# Titel\nHallo.\n"); }),
               "@article still accepts only zh-CN at the article line");

        auto micro = compile_styles(write_sheet("cov-micro.scss", R"(
            @page { size: letter; margin: 54pt; column-count: 1; font-size: 11pt; }
            document {
              letter-spacing: 0.04em;
              typiset-protrusion: auto;
              typiset-expansion: auto;
              typiset-kerning: extra;
              typiset-ligatures: none;
              hyphens: auto;
            }
            h1 { letter-spacing: 0.08em; }
        )"));
        auto micro_doc =
            compile("# Tracking\nA justified paragraph with efficient office fixtures.\n", "", micro);
        expect(!micro_doc.blocks.back().appearance.rules.empty(),
               "microtype controls survive compilation");
        auto round = decode(encode(micro_doc));
        expect(encode(round) == encode(micro_doc), "microtype TYPS round trip");
        auto micro_layout = layout(round, {612, 792});
        expect(!micro_layout.pages.empty(), "microtype document lays out");
        auto plain_sheet = compile_styles(write_sheet("cov-plain.scss", R"(
            @page { size: letter; margin: 54pt; column-count: 1; font-size: 11pt; }
        )"));
        const fs::path face = "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc";
        auto plain = fs::exists(face) ? compile("efficient", "", plain_sheet, {}, {}, {face})
                                     : compile("efficient", "", plain_sheet);
        auto tracked = fs::exists(face) ? compile("efficient", "", micro, {}, {}, {face})
                                       : compile("efficient", "", micro);
        auto plain_layout = layout(plain, {612, 792});
        auto tracked_layout = layout(tracked, {612, 792});
        auto word_span = [](const Layout& laid) {
            double left = 1e9, right = 0;
            for (const auto& line : laid.pages.front()) {
                if (line.text.find("efficient") == std::string::npos) {
                    continue;
                }
                for (const auto& run : line.runs) {
                    left = std::min(left, double(line.x) + run.offset);
                    right = std::max(right, double(line.x) + run.offset);
                    std::cout << "glyph '" << run.content << "' x=" << (line.x + run.offset)
                              << '\n';
                }
                if (line.runs.empty()) {
                    left = line.x;
                    right = line.x;
                }
            }
            return right - left;
        };
        const double before = word_span(plain_layout);
        const double after = word_span(tracked_layout);
        std::cout << "tracking word before=" << before << " after=" << after << '\n';
        expect(after > before, "letter-spacing widens the body word");

        auto notes = compile("@article\n@page 595 842 42 1 11\n# Title\nBody before the note.\n\n"
                             "[margin] Beside this place.\n\nBody after the note.\n");
        auto note_layout = layout(notes, {595, 842});
        int note_lines = 0;
        int note_x = -1;
        for (const auto& page : note_layout.pages) {
            for (const auto& line : page) {
                if (line.text.find("Beside this place") != std::string::npos) {
                    ++note_lines;
                    note_x = line.x;
                }
                expect(line.text != "note", "margin notes are not invented on every page");
            }
        }
        expect(note_lines == 1 && note_x > 400, "margin note stays at its paragraph");

        auto old = encode(compile("# Legacy\nPlain text.\n"));
        auto restored = decode(old);
        expect(restored.blocks.back().text.find("Plain") != std::string::npos,
               "old TYPS files stay readable");
    } catch (const std::exception& error) {
        std::cerr << "UNCAUGHT: " << error.what() << '\n';
        return 1;
    }
    if (failures) {
        std::cerr << failures << " checks failed\n";
        return 1;
    }
    std::cout << "coverage_engine: all checks passed\n";
    return 0;
}
