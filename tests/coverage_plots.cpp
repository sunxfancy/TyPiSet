#include <filesystem>
#include <stdexcept>
#include <string>
#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>
using namespace typiset;

static bool rejects(auto f) {
    try {
        f();
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

static std::string drawing_of(const Document& doc) {
    for (const auto& block : doc.blocks) {
        if (block.component.style == NodeStyle::drawing) {
            return block.text;
        }
    }
    throw std::runtime_error("expected a drawing");
}

TEST_CASE("legacy gantt plot and chart syntax still compiles") {
    auto plan = compile("@import gantt\n@gantt\n  start 2025-12-30\n  A: 2d\n  "
                        "B: 1d at 2025-12-30\n  Gate: milestone after A, B\n  "
                        "C: 2d after Gate");
    CHECK(drawing_of(plan).find("diamond") != std::string::npos);
    auto plot = compile("@import plot\n@plot\n  xlabel: time\n  ylabel: gain\n  x: 0..4\n  x");
    CHECK(drawing_of(plot).find("time") != std::string::npos);
    auto scatter = compile("@import charts\n@scatter\n  scale: log-x\n  1 0\n  10 40\n  100 80");
    CHECK(drawing_of(scatter).find("grid") != std::string::npos);
    auto bars = compile("@import charts\n@bars\n  A: -2\n  B: 6");
    CHECK(drawing_of(bars).find("fill") != std::string::npos);
}

TEST_CASE("gantt accepts hour slots nested groups extra links and marks") {
    auto doc = compile("@import gantt\n@gantt Day\n  start 2026-03-04\n  unit hour\n  "
                       "titles day hour\n  vrules day\n  style box\n  labels progress\n  "
                       "today 2026-03-04T02:00\n  vline 2026-03-04T01:00\n  "
                       "note 04.03.2026 Standup\n  group Hardware\n  group Board\n  "
                       "Layout: 3h progress 50\n  Route: 2h ss after Layout\n  end\n  "
                       "Bringup: 2h ff after Route\n  end\n  Freeze: milestone sf after Bringup");
    const auto ops = drawing_of(doc);
    CHECK(ops.find("Hardware") != std::string::npos);
    CHECK(ops.find("Board") != std::string::npos);
    CHECK(ops.find("50%") != std::string::npos);
    CHECK(ops.find("Layout") != std::string::npos);
    CHECK(ops.find("Standup") != std::string::npos);
    CHECK(ops.find("03-04") != std::string::npos);
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  group Empty\n  end"); }));
    CHECK(rejects(
        [] { compile("@import gantt\n@gantt\n  start 2026-03-04\n  A: 1h ss after Missing"); }));
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  unit fortnight\n  A: 1d"); }));
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  titles decade\n  A: 1d"); }));
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  A: 1d\n  end"); }));
    auto outline =
        compile("@import gantt\n@gantt\n  start 2026-03-04\n  style outline\n  Draft: 2d");
    CHECK(drawing_of(outline).find("box") != std::string::npos);
    auto filled = compile("@import gantt\n@gantt\n  start 2026-03-04\n  style fill\n  Draft: 2d");
    CHECK(drawing_of(filled).find("fill") != std::string::npos);
    auto norules = compile(
        "@import gantt\n@gantt\n  start 2026-03-04\n  vrules off\n  titles day\n  Draft: 2d");
    CHECK(drawing_of(norules).find("Draft") != std::string::npos);
    auto weeks = compile("@import gantt\n@gantt\n  start 2026-03-04\n  unit day\n  titles month "
                         "day\n  vrules week\n  Draft: 7d\n  Edit: 7d after Draft");
    CHECK(drawing_of(weeks).find("Edit") != std::string::npos);
    auto months = compile("@import gantt\n@gantt\n  start 2026-03-04\n  unit day\n  titles month\n "
                          " vrules month\n  Draft: 20d");
    CHECK(drawing_of(months).find("Draft") != std::string::npos);
    auto hgrid = compile("@import gantt\n@gantt\n  start 2026-03-04\n  unit day\n  titles month "
                         "day\n  hgrid on\n  Draft: 2d");
    CHECK(drawing_of(hgrid).find("Draft") != std::string::npos);
    auto inline_labels = compile("@import gantt\n@gantt\n  start 2026-03-04\n  unit day\n  titles "
                                 "month day\n  labels inline\n  Draft: 2d");
    CHECK(drawing_of(inline_labels).find("Draft") != std::string::npos);
}

TEST_CASE("gantt week month and alternate date forms") {
    auto weeks = compile("@import gantt\n@gantt Fab\n  start 04.03.2026\n  unit week\n  "
                         "titles month week\n  Kickoff: milestone at 2026/03/04\n  "
                         "Fab: 3w\n  Ship: milestone after Fab");
    CHECK(drawing_of(weeks).find("diamond") != std::string::npos);
    auto months = compile("@import gantt\n@gantt Year\n  start 2026-01-01\n  unit month\n  "
                          "Design: 2m\n  Build: 3m after Design");
    const auto month_ops = drawing_of(months);
    CHECK((month_ops.find("fill") != std::string::npos ||
           month_ops.find("box") != std::string::npos));
    CHECK(rejects([] { compile("@import gantt\n@gantt\n  start 31.02.2026\n  A: 1d"); }));
}

TEST_CASE("plot coordinate lists tables styles and regression") {
    auto doc = compile("@import tables\n@import plot\n@table #t Samples\n  X | Y\n  0 | 1\n  "
                       "1 | 2\n  2 | 2\n@plot Trace\n  xlabel: time\n  ylabel: gain\n  "
                       "coordinates: (0,1) (1,2) (2,2)\n  from #t: X -> Y\n  mark: square\n  "
                       "style: dashed\n  fit\n  error 1 2 0.2\n  annotate 1,2: peak\n  "
                       "ticks x: 0, 1, 2\n  axis: box");
    const auto ops = drawing_of(doc);
    CHECK(ops.find("time") != std::string::npos);
    CHECK(ops.find("peak") != std::string::npos);
    CHECK(ops.find("fit") != std::string::npos);
    CHECK(rejects([] { compile("@import plot\n@plot\n  coordinates: (1,)"); }));
    CHECK(rejects([] { compile("@import plot\n@plot\n  from #missing: x -> y"); }));
    CHECK(rejects([] { compile("@import plot\n@plot\n  style: wavy\n  x"); }));
}

TEST_CASE("plot types log axes polar smith mesh and interruptions") {
    CHECK(drawing_of(compile("@import plot\n@plot\n  smooth\n  coordinates: (0,0) (1,1) (2,0)"))
              .find("line") != std::string::npos);
    CHECK(drawing_of(compile("@import plot\n@plot\n  const\n  coordinates: (0,0) (1,1) (2,0)"))
              .find("line") != std::string::npos);
    CHECK(drawing_of(compile("@import plot\n@plot\n  comb\n  coordinates: (0,1) (1,2) (2,1)"))
              .find("line") != std::string::npos);
    CHECK(drawing_of(compile("@import plot\n@plot\n  area\n  coordinates: (0,1) (1,2) (2,1)"))
              .find("fill") != std::string::npos);
    CHECK(drawing_of(compile("@import plot\n@plot\n  closed\n  coordinates: (0,0) (1,1) (2,0)"))
              .find("fill") != std::string::npos);
    CHECK(drawing_of(compile("@import plot\n@plot\n  polar\n  x: 0..6\n  1+cos(x)")).find("grid") !=
          std::string::npos);
    CHECK(
        drawing_of(compile("@import plot\n@plot\n  smith\n  coordinates: (0.5,0.5) (1,1) (2,-0.5)"))
            .find("grid") != std::string::npos);
    CHECK(drawing_of(compile("@import plot\n@plot\n  mesh\n  coordinates: (0,0.2) (1,0.8) (2,0.4)"))
              .find("box") != std::string::npos);
    CHECK(drawing_of(compile("@import plot\n@plot\n  3d\n  x: -1..1\n  y: -1..1\n  x^2+y^2"))
              .find("line") != std::string::npos);
    auto logs = compile("@import plot\n@plot\n  log xy\n  x: 10..100\n  y: 1..2\n  log10(x)");
    CHECK(drawing_of(logs).find(" 1") != std::string::npos);
    CHECK(drawing_of(logs).find(" 2") != std::string::npos);
    auto gap = compile("@import plot\n@plot\n  x: 0..4\n  break: 1..2\n  exp(-x)");
    CHECK(drawing_of(gap).find("line") != std::string::npos);
    CHECK(rejects([] { compile("@import plot\n@plot\n  log y\n  coordinates: (1,0) (2,1)"); }));
    CHECK(rejects([] { compile("@import plot\n@plot\n  polar\n  coordinates:"); }));
}

TEST_CASE("plot expressions file rows matrix quiver histogram and patches") {
    auto extra = compile("@import plot\n@plot\n  x: 0..4\n  sinh(x)+floor(x)+min(x,2)+atan2(x,1)");
    CHECK(drawing_of(extra).find("line") != std::string::npos);
    auto file = compile("@import plot\n@plot\n  data:\n  0 1\n  1 3\n  2 2");
    CHECK(drawing_of(file).find("line") != std::string::npos);
    auto table_file =
        compile("@import tables\n@import plot\n@table #t Samples\n  X | Y\n  0 | 1\n  "
                "1 | 2\n@plot\n  file: #t: X -> Y");
    CHECK(drawing_of(table_file).find("line") != std::string::npos);
    CHECK(rejects([] { compile("@import plot\n@plot\n  file: pts.txt"); }));
    CHECK(rejects([] { compile("@import plot\n@plot\n  file: ../secret.txt"); }));
    const auto examples = std::filesystem::path(__FILE__).parent_path().parent_path() / "examples";
    auto sidecar =
        compile("@import plot\n@plot\n  file: pts.txt\n  expression: y\n  xlabel: t\n  ylabel: g",
                "",
                {},
                examples);
    CHECK(drawing_of(sidecar).find("line") != std::string::npos);
    auto expr = compile("@import tables\n@import plot\n@table #t Samples\n  X | Y\n  0 | 1\n  "
                        "1 | 2\n@plot\n  from #t: X -> Y\n  expression: y^2");
    CHECK(drawing_of(expr).find("line") != std::string::npos);
    auto dual = compile("@import plot\n@plot\n  ylabel: gain\n  y2label: current\n  "
                        "coordinates: (0,1) (1,2)\n  y2 = 0.5*x\n  y2: 0..1");
    CHECK(drawing_of(dual).find("current") != std::string::npos);
    auto sym_y = compile("@import plot\n@plot\n  symbolic y: low, mid, high, peak\n  "
                         "coordinates: (0,low) (1,mid) (2,high) (3,peak)");
    const auto sym_draw = drawing_of(sym_y);
    CHECK(sym_draw.find("peak") != std::string::npos);
    CHECK(sym_draw.find("low") != std::string::npos);
    CHECK(sym_draw.find("1.5") == std::string::npos);
    auto sym_order = compile("@import plot\n@plot\n  coordinates: (0,low) (1,peak)\n  "
                             "symbolic y: low, peak");
    CHECK(drawing_of(sym_order).find("peak") != std::string::npos);
    auto file_tbl = compile("@import tables\n@import plot\n@table #t Samples\n  X | Y\n  "
                            "0 | 1\n  1 | 2\n@plot\n  file: #t: X -> Y");
    CHECK(drawing_of(file_tbl).find("line") != std::string::npos);
    auto green = compile("@import plot\n@plot\n  color: green\n  coordinates: (0,1) (1,2)");
    CHECK(drawing_of(green).find("22,163,74") != std::string::npos);
    auto clipped = compile("@import plot\n@plot\n  x: 0..2\n  coordinates: (0,1) (1,2) (3,3)");
    CHECK(drawing_of(clipped).find("line") != std::string::npos);
    auto log_y = compile("@import plot\n@plot\n  log y\n  coordinates: (1,1) (2,10) (3,100)");
    CHECK(drawing_of(log_y).find("line") != std::string::npos);
    auto surf =
        compile("@import plot\n@plot\n  3d\n  z: 0..8\n  ticks z: 0, 2, 4, 6, 8\n  x^2+y^2");
    const auto surf_draw = drawing_of(surf);
    CHECK(surf_draw.find(" 8") != std::string::npos);
    CHECK(surf_draw.find(" 0") != std::string::npos);
    auto styled = compile("@import plot\n@axis Trace\n  style: scientific\n  "
                          "coordinates: (0,1) (1,2) (2,1)\n  legend: samples");
    CHECK(drawing_of(styled).find("samples") != std::string::npos);
    auto matrix = compile("@import plot\n@plot\n  matrix: 1 2; 3 4");
    CHECK(drawing_of(matrix).find("map") != std::string::npos);
    auto quiver = compile("@import plot\n@plot\n  quiver: 0 0 1 1; 1 1 1 -0.5");
    CHECK(drawing_of(quiver).find("line") != std::string::npos);
    auto hist = compile("@import plot\n@plot\n  hist\n  coordinates: (0,1) (1,2) (2,2) (3,4)");
    CHECK(drawing_of(hist).find("fill") != std::string::npos);
    auto patch = compile("@import plot\n@plot\n  patch: (0,0) (1,1) (2,0)");
    CHECK(drawing_of(patch).find("fill") != std::string::npos);
    auto stacked = compile("@import plot\n@plot\n  stacked\n  coordinates: (0,1) (1,1)\n  "
                           "coordinates: (0,2) (1,2)");
    CHECK(drawing_of(stacked).find("line") != std::string::npos);
    auto group = compile("@import plot\n@plot Pair\n  group:\n  x\n  group:\n  -x");
    CHECK(drawing_of(group).find("P1") != std::string::npos);
    CHECK(rejects([] { compile("@import plot\n@plot\n  quiver: 1 2 3"); }));
    CHECK(rejects([] { compile("@import plot\n@plot\n  matrix: 1 2; 3"); }));
}

TEST_CASE("charts add titles legends ticks extra series and plot families") {
    auto titled = compile("@import charts\n@bars Load\n  xlabel: batch\n  ylabel: ms\n  "
                          "legend: Serial\n  ticks: 0, 2, 4\n  A: 1\n  B: 3");
    CHECK(drawing_of(titled).find("batch") != std::string::npos);
    auto many = compile("@import tables\n@import charts\n@table #t Values\n  "
                        "N | A | B | C\n  1 | 1 | 2 | 3\n  2 | 2 | 3 | 4\n"
                        "@line Trend\n  from #t: N -> A, B, C");
    CHECK(drawing_of(many).find("A") != std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@histogram\n  1\n  2\n  2\n  3\n  5")).find("fill") !=
          std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@boxplot\n  a: 1\n  b: 2\n  c: 3\n  d: 8"))
              .find("box") != std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@comb\n  A: 1\n  B: 3\n  C: 2")).find("line") !=
          std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@quiver\n  0 0 1 1\n  1 1 0 1")).find("line") !=
          std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@stacked\n  A: 1\n  B: 2")).find("fill") !=
          std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@area\n  A: 1\n  B: 2")).find("fill") !=
          std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@area\n  A: 1\n  B: 2")).find("line") !=
          std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@smooth\n  A: 1\n  B: 3\n  C: 2")).find("line") !=
          std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@stairs\n  A: 1\n  B: 3\n  C: 2")).find("line") !=
          std::string::npos);
    auto fit = compile("@import charts\n@scatter\n  fit\n  xlabel: x\n  0 1\n  1 2\n  2 2");
    CHECK(drawing_of(fit).find("x") != std::string::npos);
    auto err = compile("@import charts\n@bars\n  A: 2 ± 0.3\n  B: 3 +/- 0.4");
    CHECK(drawing_of(err).find("line") != std::string::npos);
    CHECK(rejects([] { compile("@import charts\n@histogram\n"); }));
    CHECK(rejects([] { compile("@import charts\n@quiver\n  1 2 3"); }));
    CHECK(rejects([] { compile("@import charts\n@bars\n  xlabel:\n  A: 1"); }));
    CHECK(rejects([] { compile("@import charts\n@line\n  mark: star\n  A: 1\n  B: 2"); }));
}

TEST_CASE("compatibility snippets from the plot examples still compile") {
    CHECK(drawing_of(
              compile("@import gantt\n@gantt Plan\n  start 2026-05-04\n  Design: 2d\n  "
                      "Board: 5d\n  Firmware: 4d after Design\n  Test: 3d after Board, Firmware"))
              .find("fill") != std::string::npos);
    CHECK(drawing_of(compile("@import gantt\n@gantt\n  group Review\n  Draft: 3d progress 40\n  "
                             "Edit: 2d after Draft"))
              .find("Review") != std::string::npos);
    CHECK(drawing_of(compile("@import plot\n@plot\n  x: 0..4\n  y: 0..1\n  1/sqrt(1+x^2)"))
              .find("line") != std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@scatter\n  0 0.1\n  1 0.3\n  2 0.3")).find("fill") !=
          std::string::npos);
    CHECK(drawing_of(compile("@import charts\n@scatter\n  scale: log-log\n  100 0.1\n  1000 1\n  "
                             "10000 10"))
              .find("grid") != std::string::npos);
}
