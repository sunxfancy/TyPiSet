#include <typiset/reading.hpp>
#include <typiset/view_plan.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
#include <stdexcept>

namespace {
using namespace typiset;

DocumentCatalog reports() {
    Document a;
    Document b;
    a.blocks = {{1, "Results"}, {0, "ms"}, {0, "Time 12"}};
    b.blocks = {{0, "Time 15"}, {0, "ms"}};
    DocumentCatalog catalog;
    catalog.add({a, "A", "old", {"title", "unit", "time"}});
    catalog.add({b, "A", "new", {"time", "unit"}});
    catalog.add({b, "B", "v1", {"time", "unit"}});
    return catalog;
}
} // namespace

TEST_CASE("plan: pin context, bind revisions explicitly and track gaps after catalog teardown") {
    ViewPlan plan;
    plan.items = {
        {"a", {{"A", "", "time"}}, "timing", {}, {{"unit", {"A", "", "unit"}}}},
        {"b", {{"B", "v1", "time"}}, "timing", {}, {{"precision", {"B", "v1", "precision"}}}}};
    auto old = plan.execute(reports(), {{"A", "old"}});
    auto next = plan.execute(reports(), {{"A", "new"}});
    CHECK(old.occurrences().size() == 4);
    CHECK(old.occurrences().at(0).context == "ancestor");
    CHECK(old.reference(1).node == "unit");
    CHECK(old.reference(2).revision == "old");
    CHECK(next.reference(1).revision == "new");
    CHECK(old.gaps().size() == 1);
    CHECK(old.gaps().front().reason == "precision");
    CHECK(old.confirmed(0));
    CHECK(!old.confirmed(1));
    CHECK(old.changes_since(old).empty());
    CHECK(next.changes_since(old).at(0) == "a");
    CHECK(old.resolve().reference(2) == old.reference(2));
    auto unbound = plan.execute(reports());
    CHECK(unbound.gaps().size() == 2);

    QueryView reading(old);
    CHECK(reading.annotation(3).find("Unconfirmed") != std::string::npos);
    CHECK(reading.rows(ReadingMode::compare).at(2).passages.size() == 2);
    CHECK(reading.rows(ReadingMode::topic).size() == 4);
    auto wide = continuous(reading, ReadingMode::compare, {800});
    auto narrow = continuous(reading, ReadingMode::compare, {160});
    auto position = [](const ReadingFlow& layout, size_t passage) {
        for (const auto& origin : layout.origins) {
            if (!origin.label && origin.passage == passage) {
                return origin.top;
            }
        }
        throw std::runtime_error("missing passage");
    };
    CHECK(position(wide, 2) == position(wide, 3));
    CHECK(position(narrow, 2) < position(narrow, 3));
    auto pages = paginate(reading, ReadingMode::evidence, {320, 600});
    CHECK(pages.origins.back().back().passage == 3);
}

TEST_CASE("plan: original order, stable prerequisites, filters and cycle diagnostics") {
    ViewPlan plan;
    plan.items = {{"time", {{"A", "old", "time"}}, "timing", {}, {}, false},
                  {"unit", {{"A", "old", "unit"}}, "", {}, {}, false},
                  {"copy", {{"A", "old", "time"}}, "timing", {}, {}, false}};
    auto catalog = reports();
    auto ordered = plan.execute(catalog);
    CHECK(ordered.reference(0).node == "unit");
    CHECK(QueryView(ordered).rows(ReadingMode::compare).size() == 3);
    plan.items[1].prerequisites = {"time"};
    CHECK(plan.execute(catalog).reference(0).node == "time");
    plan.items[0].contains = "absent";
    auto filtered = plan.execute(catalog);
    CHECK(filtered.occurrences().size() == 2);
    CHECK(!filtered.confirmed(1));
    plan.items[0].prerequisites = {"unit"};
    plan.items[2].prerequisites = {"unit"};
    bool rejected = false;
    try {
        plan.execute(catalog);
    } catch (const Error& error) {
        CHECK(error.code() == ErrorCode::argument);
        std::string message = error.what();
        rejected = message.find("time") != message.npos && message.find("unit") != message.npos &&
                   message.find("copy") == message.npos;
    }
    CHECK(rejected);
}

TEST_CASE("plan: comparison respects both contexts and rejects simultaneous prerequisites") {
    ViewPlan plan;
    plan.items = {{"a", {{"A", "old", "time"}}, "time"},
                  {"b", {{"B", "v1", "time"}}, "time", {}, {{"unit", {"B", "v1", "unit"}}}}};
    auto catalog = reports();
    QueryView reading(plan.execute(catalog));
    auto rows = reading.rows(ReadingMode::compare);
    CHECK(rows.size() == 3);
    CHECK(rows.at(1).passages.at(0) == 2);
    CHECK(rows.back().passages.size() == 2);
    plan.items[1].prerequisites = {"a"};
    QueryView conflict(plan.execute(catalog));
    CHECK(conflict.rows(ReadingMode::topic).size() == 4);
    bool rejected = false;
    try {
        conflict.rows(ReadingMode::compare);
    } catch (const Error& error) {
        rejected = error.code() == ErrorCode::argument;
    }
    CHECK(rejected);
}

TEST_CASE("plan: pin subtree and preserve gaps when a bound node disappears") {
    ViewPlan plan;
    plan.items = {{"chapter", {{"A", "", "title"}, Scope::subtree}},
                  {"result", {{"B", "v1", "time"}}, "", {"chapter"}}};
    auto old = plan.execute(reports(), {{"A", "old"}});
    CHECK(old.items().front().selection.ref.revision == "old");
    CHECK(plan.items.front().selection.ref.revision.empty());
    CHECK(old.occurrences().size() == 4);
    CHECK(old.reference(2).node == "time");
    auto next = plan.execute(reports(), {{"A", "new"}});
    CHECK(next.occurrences().size() == 1);
    CHECK(next.gaps().size() == 2);
    CHECK(next.gaps().back().ref.revision == "new");
    CHECK(!next.confirmed(1));
    CHECK(next.changes_since(old).size() == 2);
    CHECK(old.confirmed(1));
}

TEST_CASE("plan: round trip explicit and bound rules with context") {
    typiset::ViewPlan plan;
    auto& item = plan.items.emplace_back();
    item.id = "a \"quoted\" title";
    item.selection = {{"book", "", "chapter"}, typiset::Scope::subtree};
    item.required.push_back({"unit", {"other", "2", "a"}});
    item.prerequisites.push_back("intro");
    item.ancestors = false;
    item.contains = "测试";
    item.group = "compare";
    CHECK(typiset::ViewPlan::decode(plan.encode()).encode() == plan.encode());
}
