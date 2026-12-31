#include <typiset/book.hpp>
#include <typiset/reading.hpp>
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
    auto ir =
        compile_ir("## Head {#a}\n<note class='entry'>\nA <term>word</term>.\n</note>\n\nTail.",
                   {.styles = sheet});
    const auto doc = lower_ir(ir);
    const std::vector<Target> sizes = {{320, 480}, {595, 842}};
    auto bytes = encode_book(ir, doc, {.targets = sizes});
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
    CHECK(encode_book(restored, lower_ir(restored), {.targets = sizes}) == bytes);
    for (auto t : sizes) {
        CHECK(pdf(book.page(t, 1)) == pdf(layout(doc, t)));
    }
    CHECK(rejected([&] { book.page(sizes[0], 0); }));
    CHECK(rejected([&] { book.page(sizes[0], 2); }));
    CHECK(rejected([&] { book.page({321, 480}, 1); }));
    CHECK(rejected([&] { book.node(9999); }));
    CHECK(rejected([&] { encode_book(ir, doc, {.targets = {sizes[0], sizes[0]}}); }));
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
    auto bytes = encode_book(ir, doc, {.targets = {target}});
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

TEST_CASE("publication: revisions share compressed content and restore independent keys") {
    Sample file{"snapshot-revisions.typsnap"};
    {
        Document doc;
        doc.blocks = {{1, "Title"}, {0, "Body"}};
        std::vector<DocumentSnapshot> input;
        input.emplace_back(doc, "manual", "v1", std::vector<std::string>{"title", "text"});
        input.emplace_back(doc, "manual", "v2", std::vector<std::string>{"heading", "body"});
        auto bytes = encode_publication(input);
        CHECK(!is_book(bytes));
        // Two key tables, two shared blocks, manifest, index and root.
        CHECK(static_cast<unsigned char>(bytes.at(8)) == 7);
        file.save(bytes);
        input.push_back(input.front());
        CHECK(rejected([&] { encode_publication(input); }));
    }
    DocumentCatalog catalog;
    {
        PublicationReader reader(file.path);
        CHECK(reader.entries().size() == 2);
        CHECK(reader.stats().chunks == 1);
        CHECK(reader.locate({"manual", "v2", "body"}) == 1);
        CHECK(reader.locate({"manual", "v2", "heading"}) == 0);
        CHECK(reader.stats().chunks == 2);
        catalog.add(reader.load(reader.entries()[1]));
        CHECK(reader.stats().chunks == 5);
        catalog.add(reader.load({"manual", "v1"}));
    }
    auto result =
        catalog.compose({{{"manual", "v2", "body"}}, {{"manual", "v1", "title"}, Scope::subtree}});
    CHECK(result.reference(2).node == "text");
    CHECK(continuous(result.view(), {320}).fragments.at(0).line.text == "Body");
}

TEST_CASE("publication: embedded image, formula and links survive independent reopening") {
    Sample file{"snapshot-rich.typsnap"};
    auto doc = compile("Inline $x$.");
    doc.blocks.push_back({0, "Image", Role::figure});
    doc.blocks.back().image = {320, 320, std::string(320 * 320 * 3, 'x')};
    doc.blocks.back().component.anchor = "figure";
    doc.blocks[0].links = {{0, 6, "figure"}};
    DocumentSnapshot snapshot(doc, "figures", "1", {"intro", "img"});
    const auto bytes = encode_publication(std::span(&snapshot, 1));
    CHECK(bytes.size() < doc.blocks.back().image.rgb.size());
    file.save(bytes);
    PublicationReader reader(file.path);
    auto loaded = reader.load({"figures", "1"});
    CHECK(reader.stats().chunks == 8);
    CHECK(encode(loaded.view().document()) == encode(doc));
    CHECK(loaded.relations().size() == 1);
    CHECK(loaded.relations()[0].target.value() == 1);
    CHECK(pdf(paginate(loaded.view(), {595, 842})) == pdf(layout(doc, {595, 842})));
}

TEST_CASE("publication: damaged key frame is isolated and invalid roots fail closed") {
    Sample file{"snapshot-corrupt.typsnap"};
    Document a;
    Document b;
    a.blocks = {{0, "A"}};
    b.blocks = {{0, "B"}};
    const DocumentSnapshot input[] = {{a, "A", "1", {"a"}}, {b, "B", "1", {"b"}}};
    auto bytes = encode_publication(input);
    bytes.at(24) ^= 1;
    file.save(bytes);
    {
        PublicationReader reader(file.path);
        CHECK(rejected([&] { reader.load({"A", "1"}); }));
        CHECK(reader.load({"B", "1"}).reference(0).node == "b");
    }
    bytes.pop_back();
    file.save(bytes);
    CHECK(rejected([&] { PublicationReader bad(file.path); }));
}

TEST_CASE("publication: merge compressed revisions, remove sources and merge again") {
    Sample merged{"merged.typsnap"};
    {
        Sample a{"shelf-a.typsnap"};
        Sample b{"shelf-b.typsnap"};
        Document manual;
        Document report;
        Document textbook;
        manual.blocks = {{0, "Manual"}};
        report.blocks = {{0, "Report"}};
        textbook.blocks = {{0, "Textbook"}};
        const DocumentSnapshot left[] = {{manual, "M", "1", {"a"}}, {report, "R", "1", {"a"}}};
        const DocumentSnapshot right[] = {{manual, "M", "1", {"a"}}, {textbook, "T", "1", {"a"}}};
        a.save(encode_publication(left));
        b.save(encode_publication(right));
        const std::filesystem::path paths[] = {a.path, b.path};
        const auto [bytes, io] = merge_publications(paths);
        merged.save(bytes);
        CHECK(io.chunks == 2);
        const DocumentSnapshot conflict[] = {{report, "M", "1", {"a"}}};
        b.save(encode_publication(conflict));
        CHECK(rejected([&] { merge_publications(paths); }));
        auto damaged = encode_publication(right);
        damaged.at(24) ^= 1;
        b.save(damaged);
        CHECK(rejected([&] { merge_publications(paths); }));
    }
    Sample repeated{"remerged.typsnap"};
    const std::filesystem::path paths[] = {merged.path, merged.path};
    repeated.save(merge_publications(paths).bytes);
    PublicationReader reader(repeated.path);
    CHECK(reader.entries().size() == 3);
    CHECK(reader.shelves().size() == 7);
    CHECK(reader.shelves().back().children.size() == 2);
    CHECK(reader.shelves()[2].children.size() == 2);
    CHECK(reader.shelves()[0].documents[0] == reader.shelves()[1].documents[0]);
    const auto hits = reader.search("MANUAL");
    CHECK(hits.size() == 1);
    CHECK(hits.at(0).ref.document == "M");
    CHECK(reader.stats().chunks == 3); // root, one segment, one key table
    CHECK(reader.search("no such passage").empty());
    CHECK(reader.stats().chunks == 3);
    CHECK(reader.block(hits.at(0).ref).text == "Manual");
    CHECK(reader.stats().chunks == 5); // manifest and selected block
    CHECK(reader.entries()[0].document == "M");
    CHECK(reader.entries()[1].document == "R");
    CHECK(reader.entries()[2].document == "T");
    DocumentCatalog catalog;
    for (const auto& entry : reader.entries()) {
        catalog.add(reader.load(entry));
    }
    const auto result = catalog.compose({{{"T", "1", "a"}}, {{"M", "1", "a"}}, {{"R", "1", "a"}}});
    const auto lines = continuous(result.view(), {320});
    CHECK(lines.fragments.at(0).line.text == "Textbook");
    CHECK(lines.fragments.at(1).line.text == "Manual");
    CHECK(lines.fragments.at(2).line.text == "Report");
}

TEST_CASE("publication: v17 builds search immediately after merge without body reads") {
    Sample first{"indexed-a.typs"};
    Sample second{"indexed-b.typs"};
    Sample merged{"indexed-merged.typs"};
    const auto ir = compile_ir("Heading\n\nBanana and BANANA.\n\nTail");
    const auto doc = lower_ir(ir);
    auto a = encode_book(ir, doc, {.document_id = "A", .revision = "1"});
    CHECK(static_cast<unsigned char>(a.at(4)) == 17);
    first.save(a);
    second.save(encode_book(ir, doc, {.document_id = "B", .revision = "1"}));
    const std::filesystem::path paths[] = {first.path, second.path, first.path};
    const auto [bytes, io] = merge_publications(paths);
    merged.save(bytes);
    CHECK(io.chunks == 6); // book and publication directories only
    PublicationReader reader(merged.path);
    CHECK(reader.entries().size() == 2);
    CHECK(reader.shelves().back().children.size() == 3);
    auto hits = reader.search("ana");
    CHECK(hits.size() == 8);
    CHECK(hits.at(0).ref.document == "A");
    CHECK(hits.at(4).ref.document == "B");
    CHECK(hits.at(0).begin == 1);
    CHECK(hits.at(0).end == 4);
    CHECK(hits.at(1).begin == 3);
    CHECK(reader.search("banana", 1).size() == 1);
    CHECK(reader.search("headingbanana").empty());
    CHECK(rejected([&] { reader.search(""); }));
    CHECK(reader.block(hits.at(0).ref).text == "Banana and BANANA.");
}

TEST_CASE("publication: search streams past the materialized default limit") {
    Sample file{"search-utf8.typsnap"};
    Document doc;
    doc.blocks = {{0, std::string(1200, 'a')}};
    const DocumentSnapshot input[] = {{doc, "a", "1", {"first"}}, {doc, "a", "2", {"second"}}};
    file.save(encode_publication(input));
    PublicationReader reader(file.path);
    size_t count = 0;
    reader.visit_hits("A", [&](const SearchHit&) {
        ++count;
        return true;
    });
    CHECK(count == 2400);
    CHECK(reader.search(std::string(65, 'A'), 2).size() == 2);
    // The same prepared query crosses revisions at the positional/KMP boundary.
    for (size_t width : {64u, 65u}) {
        const std::string phrase(width, 'A');
        const QueryView view(reader, phrase);
        const auto passages = view.passages();
        CHECK(passages.size() == 2);
        for (const auto& passage : passages) {
            CHECK(passage.matches.size() == 1201 - width);
            CHECK(passage.matches.front().begin == 0);
            CHECK(passage.matches.back().end == 1200);
        }
    }
    CHECK(reader.search("a", 0).empty());
    CHECK(rejected([&] { reader.search("\xff"); }));
}

TEST_CASE("reading: pin matching blocks and compare anchors independently of source order") {
    const auto view = [&] {
        Sample file{"reading.typsnap"};
        Document a;
        Document b;
        a.blocks = {{0, "Red red"}, {0, "Omitted"}, {0, "Red x"}, {0, "Red y"}};
        b.blocks = {{0, "Red Y2"}, {0, "Red X2"}, {0, "Red B"}};
        a.blocks[2].component.anchor = b.blocks[1].component.anchor = "x";
        a.blocks[3].component.anchor = b.blocks[0].component.anchor = "y";
        const DocumentSnapshot docs[] = {{a, "A", "1", {"a", "skip", "x", "y"}},
                                         {b, "B", "2", {"y", "x", "b"}}};
        file.save(encode_publication(docs));
        PublicationReader reader(file.path);
        const QueryView missing(reader, "nothing");
        CHECK(missing.passages().empty());
        CHECK(reader.stats().chunks == 1);
        QueryView pinned(reader, "red");
        CHECK(reader.stats().chunks == 13); // root + two (index, keys, manifest, three blocks)
        return pinned;
    }();
    auto hits = view.passages();
    CHECK(hits.size() == 6);
    CHECK(hits[0].matches.size() == 2);
    CHECK(hits[0].matches[1].begin == 4);
    CHECK(hits[0].matches[1].end == 7);
    const auto rows = view.rows(ReadingMode::compare);
    CHECK(rows.size() == 3);
    CHECK(rows[0].passages.at(1) == 5);
    CHECK(rows[1].name == "Anchor x");
    CHECK(rows[1].passages.at(1) == 4);
    CHECK(rows[2].passages.at(1) == 3);
    const auto topic = continuous(view, ReadingMode::topic, {600});
    CHECK(topic.lines.size() == 8);
    CHECK(topic.lines.at(0).text == "A @ 1");
    CHECK(topic.lines.at(4).text == "B @ 2");
    const auto wide = continuous(view, ReadingMode::compare, {600});
    const auto narrow = continuous(view, ReadingMode::compare, {240});
    CHECK(wide.lines.at(2).text == "Red red");
    CHECK(wide.lines.at(3).text == "Red B");
    CHECK(wide.lines.at(2).x < wide.lines.at(3).x);
    CHECK(wide.origins.at(2).top == wide.origins.at(3).top);
    CHECK(narrow.lines.at(1).text == "Red red");
    CHECK(narrow.lines.at(3).text == "Red B");
    CHECK(narrow.lines.at(1).x == narrow.lines.at(3).x);
    CHECK(narrow.origins.at(1).top < narrow.origins.at(3).top);
    CHECK(narrow.origins.at(1).row == narrow.origins.at(3).row);
    auto evidence = continuous(view, ReadingMode::evidence, {600});
    CHECK(evidence.lines.at(0).text == "A @ 1 / a | bytes [0,3) [4,7)");
    for (auto mode : {ReadingMode::topic, ReadingMode::compare, ReadingMode::evidence}) {
        auto pages = paginate(view, mode, {600, 120});
        CHECK(pages.layout.pages.size() > 1);
        CHECK(pdf(pages.layout).starts_with("%PDF"));
        size_t bodies = 0;
        for (size_t i = 0; i < pages.layout.pages.size(); ++i) {
            const auto& lines = pages.layout.pages[i];
            CHECK(lines.size() == pages.origins.at(i).size());
            for (size_t j = 0; j < lines.size(); ++j) {
                auto origin = pages.origins[i][j];
                CHECK(origin.bottom <= 110);
                if (!origin.label) {
                    ++bodies;
                    CHECK(lines[j].text == hits[origin.passage].block.text);
                }
            }
        }
        CHECK(bodies == 6);
    }
}

TEST_CASE("reading: evidence keeps link provenance and projects inline formulas") {
    Sample file{"reading-math.typs"};
    auto ir = compile_ir("See $x$ here.");
    auto doc = lower_ir(ir);
    doc.blocks[0].links = {{0, 3, "https://github.com/example/repo"}};
    file.save(encode_book(ir, doc, {.document_id = "math", .revision = "1"}));
    PublicationReader reader(file.path);
    QueryView view(reader, "see");
    CHECK(view.passages()[0].block.formulas.size() == 1);
    auto flow = continuous(view, ReadingMode::evidence, {600});
    CHECK(flow.lines.front().text.find("ref https://github.com/example/repo") != std::string::npos);
    CHECK(!flow.lines.back().runs.empty());
    CHECK(pdf(paginate(view, ReadingMode::evidence, {400, 320}).layout).starts_with("%PDF"));
}

TEST_CASE("publication: distinguish v17 image documents from books and retain image geometry") {
    Sample file{"snapshot-pivot.typsnap"};
    Document doc;
    doc.blocks = {{0, "Image", Role::figure}};
    auto& img = doc.blocks[0].image;
    img = {2, 1, "abcdef"};
    img.pivot_x = -2;
    img.pivot_y = 4;
    img.ref_width = 5;
    img.ref_height = 3;
    auto raw = encode(doc);
    CHECK(raw.at(4) == 17);
    CHECK(!is_book(raw));
    CHECK(encode(decode(raw)) == raw);
    DocumentSnapshot snapshot(doc, "image", "one", {"figure"});
    file.save(encode_publication(std::span(&snapshot, 1)));
    PublicationReader reader(file.path);
    auto loaded = reader.load({"image", "one"});
    CHECK(encode(loaded.view().document()) == raw);
}

TEST_CASE(
    "book: a reusable configuration produces matching snapshots and independent PDF exports") {
    const CompileOptions options{.styles = {.css = "p {text-align:right; white-space:nowrap;}"}};
    const std::string source = "@article\n# Sample\n\n## Heading\n\nA paragraph.";
    const auto snapshot = compile_snapshot(source, options);
    const auto expected = encode(snapshot.document);
    CHECK(encode(compile(source, options)) == expected);
    CHECK(encode(lower_ir(snapshot.ir, options)) == expected);
    const auto bytes =
        encode_book(snapshot, {.targets = {{320, 480}}, .document_id = "sample", .revision = "v1"});
    const auto restored = decode(bytes);
    CHECK(encode(restored) == expected);
    const auto& paragraph = restored.blocks.back().appearance.paragraph;
    CHECK(paragraph.alignment == TextAlign::right);
    CHECK(paragraph.white_space == WhiteSpace::nowrap);

    auto pages = layout(restored, {320, 480});
    pages.paper.title = "Sample";
    const auto plain = pdf(pages, {.include_outlines = false, .include_metadata = false});
    CHECK(plain.find("/Outlines") == std::string::npos);
    CHECK(plain.find("/Info ") == std::string::npos);
    const auto full = pdf(pages);
    CHECK(full.find("/Outlines") != std::string::npos);
    CHECK(full.find("/Info ") != std::string::npos);
}
