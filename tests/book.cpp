#include <typiset/book.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
#include <fstream>
#include <stdexcept>

namespace {
using namespace typiset;

struct Sample {
    std::filesystem::path path;

    void save(const std::string& bytes) const {
        std::ofstream f(path, std::ios::binary);
        f.exceptions(std::ios::failbit | std::ios::badbit);
        f << bytes;
    }

    ~Sample() {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
};

bool rejected(auto action) {
    try {
        action();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}
} // namespace

TEST_CASE("book: exact IR round trip, isolated chunks and target-specific page lookup") {
    Stylesheet sheet;
    sheet.pages.push_back({{320, 480}, 24, 1, 12});
    sheet.css =
        "note {color:navy;} @media (max-width: 360pt){p{font-size:10pt;}} term{font-style:italic;}";
    auto ir = compile_ir(
        "## Head {#a}\n<note class='entry'>\nA <term>word</term>.\n</note>\n\nTail.", "", sheet);
    const auto doc = lower_ir(ir);
    const std::vector<Target> sizes = {{320, 480}, {595, 842}};
    auto bytes = encode_book(ir, doc, sizes);
    CHECK(is_book(bytes));
    CHECK(encode(decode(bytes)) == encode(doc));
    Sample tmp{"book-ir.typs"};
    tmp.save(bytes);
    BookReader book(tmp.path);
    CHECK(book.indexes().size() == 2);
    CHECK(book.stats().chunks == 1);
    CHECK(book.node(3).attributes.at(0).second == "entry");
    CHECK(book.stats().chunks == 2);
    CHECK(book.node(4).tag == "p");
    CHECK(book.stats().chunks == 2);
    CHECK(book.flow_line(0).node == ir.flow.at(0).node);
    CHECK(book.flow_line(1).prefix == ir.flow.at(1).prefix);
    CHECK(book.stats().chunks == 3);
    CHECK(book.flow_count() == ir.flow.size());
    CHECK(book.node_count() == ir.nodes.size());
    CHECK(rejected([&] { book.flow_line(book.flow_count()); }));
    auto restored = book.ir();
    CHECK(restored.nodes.at(4).css.rules.at(0).condition.max_width == 360);
    CHECK(restored.nodes.at(5).inline_element);
    CHECK(encode_book(restored, lower_ir(restored), sizes) == bytes);
    for (auto t : sizes) {
        CHECK(pdf(book.page(t, 1)) == pdf(layout(doc, t)));
    }
    CHECK(rejected([&] { book.page(sizes[0], 0); }));
    CHECK(rejected([&] { book.page(sizes[0], 2); }));
    CHECK(rejected([&] { book.page({321, 480}, 1); }));
    CHECK(rejected([&] { book.node(9999); }));
    CHECK(rejected([&] { encode_book(ir, doc, {sizes[0], sizes[0]}); }));
}

TEST_CASE("book: corrupt XML does not force a page read to touch XML") {
    const auto ir = compile_ir("Text.");
    const auto doc = lower_ir(ir);
    auto bytes = encode_book(ir, doc);
    Sample tmp{"book-corrupt.typs"};
    auto broken = bytes;
    broken.at(24) ^= 1;
    tmp.save(broken);
    {
        BookReader book(tmp.path);
        CHECK(pdf(book.page({595, 842}, 1)) == pdf(layout(doc, {595, 842})));
        CHECK(rejected([&] { book.ir(); }));
    }
    tmp.save(bytes.substr(0, bytes.size() - 1));
    CHECK(rejected([&] { BookReader file(tmp.path); }));
    broken = bytes;
    broken.at(12) ^= 8;
    tmp.save(broken);
    CHECK(rejected([&] { BookReader file(tmp.path); }));
    bytes.at(bytes.size() - 25) ^= 1;
    tmp.save(bytes);
    CHECK(rejected([&] { BookReader(tmp.path).page({595, 842}, 1); }));
}

TEST_CASE("book: thousands of pages seek directly and match sequential layout") {
    std::string text;
    for (int i = 0; i < 4000; ++i) {
        text += "Entry " + std::to_string(i) +
                ". Short paragraphs make every page different. Reading order is stable across a "
                "page boundary.\n\n";
    }
    const Target target{150, 150};
    auto ir = compile_ir(text);
    auto doc = lower_ir(ir);
    auto full = layout(doc, target);
    const auto n = static_cast<unsigned>(full.pages.size());
    CHECK(n >= 3000);
    Sample file{"book-long.typs"};
    auto bytes = encode_book(ir, doc, {target});
    file.save(bytes);
    for (unsigned i : {1U, 2345U, n}) {
        BookReader book(file.path);
        CHECK(book.indexes().at(0).pages == n);
        auto page = book.page(target, i);
        CHECK(book.stats().chunks == 2);
        CHECK(book.stats().bytes_read < bytes.size() / 20);
        Layout expected{target, {full.pages.at(i - 1)}};
        CHECK(pdf(page) == pdf(expected));
    }
}
