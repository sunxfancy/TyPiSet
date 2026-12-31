#include <typiset/book.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
#include <fstream>

TEST_CASE("reader: cached page revisits avoid IO and preserve target isolation") {
    using namespace typiset;
    const auto ir = compile_ir("## A\n\nBody");
    const auto doc = lower_ir(ir);
    const Target a{320, 600};
    const Target b{612, 792};
    const std::filesystem::path path = "cached-pages.typs";
    std::ofstream(path, std::ios::binary) << encode_book(ir, doc, {.targets = {a, b}});
    {
        BookReader book(path);
        auto first = book.page(a, 1);
        CHECK(pdf(book.page(b, 1)) == pdf(layout(doc, b)));
        const auto cold = book.stats();
        CHECK(cold.page_hits == 0);
        CHECK(pdf(book.page(a, 1)) == pdf(first));
        CHECK(book.stats().page_hits == 1);
        CHECK(book.stats().bytes_read == cold.bytes_read);
        CHECK(book.stats().bytes_expanded == cold.bytes_expanded);
        CHECK(cold.cached_pages == 2);
        CHECK(cold.cached_page_bytes > 0);
        book.set_page_cache_bytes(cold.cached_page_bytes - 1);
        CHECK(book.stats().cached_pages == 1);
        CHECK(pdf(book.page(a, 1)) == pdf(first));
        CHECK(book.stats().page_hits == 2);
        CHECK(book.stats().bytes_read == cold.bytes_read);
        const auto payload = book.stats().cached_page_bytes;
        book.set_page_cache_bytes(payload - 1);
        CHECK(book.stats().cached_pages == 0);
        CHECK(pdf(book.page(a, 1)) == pdf(first));
        CHECK(book.stats().cached_page_bytes == 0);
        book.set_page_cache_bytes(payload);
        CHECK(pdf(book.page(a, 1)) == pdf(first));
        CHECK(book.stats().cached_page_bytes == payload);
        book.set_page_cache_bytes(0);
        CHECK(book.stats().cached_pages == 0);
        const auto before = book.stats().chunks;
        CHECK(pdf(book.page(a, 1)) == pdf(first));
        CHECK(book.stats().chunks == before + 1);
        CHECK(book.stats().cached_page_bytes == 0);
    }
    std::filesystem::remove(path);
}

#ifdef TYPISET_SCRIPT_FONTS
TEST_CASE("reader: shared fonts survive reader destruction and mutable page edits") {
    using namespace typiset;
    const Target t{320, 600};
    const std::string source = "## Heading\n\nText";
    const auto ir = compile_ir(source);
    const auto font = std::filesystem::path(TYPISET_SCRIPT_FONTS) / "NotoSerif.ttf";
    const auto doc = compile(source, {.fonts = {.regular = {font}}});
    const std::filesystem::path path = "shared-fonts.typs";
    std::ofstream(path, std::ios::binary) << encode_book(ir, doc, {.targets = {t}});
    Layout saved{};
    {
        BookReader book(path);
        saved = book.shared_page(t, 1);
        CHECK(!saved.font_resources().empty());
        CHECK(saved.fonts.empty());
        book.set_page_cache_bytes(0);
        auto again = book.shared_page(t, 1);
        CHECK(saved.shared_fonts.get() == again.shared_fonts.get());
        auto editable = book.page(t, 1);
        CHECK(pdf(saved) == pdf(editable));
        editable.fonts.clear();
    }
    std::filesystem::remove(path);
    CHECK(pdf(saved) == pdf(layout(doc, t)));
}
#endif
