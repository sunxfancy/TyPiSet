#include <memory>
#include <quickjs.h>
#include <sstream>
#include <stdexcept>
#include <typiset/typiset.hpp>
namespace typiset {
static std::string transform(const std::string &input,
                             const std::string &script) {
  std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> rt(JS_NewRuntime(),
                                                           JS_FreeRuntime);
  if (!rt)
    throw std::bad_alloc();
  JS_SetMemoryLimit(rt.get(), 64 * 1024 * 1024);
  int budget = 10000;
  JS_SetInterruptHandler(
      rt.get(),
      [](JSRuntime *, void *p) -> int { return --*static_cast<int *>(p) <= 0; },
      &budget);
  std::unique_ptr<JSContext, decltype(&JS_FreeContext)> ctx(
      JS_NewContext(rt.get()), JS_FreeContext);
  auto c = ctx.get();
  if (!c)
    throw std::bad_alloc();
  auto global = JS_GetGlobalObject(c);
  JS_SetPropertyStr(c, global, "markdown",
                    JS_NewStringLen(c, input.data(), input.size()));
  JS_FreeValue(c, global);
  auto result = JS_Eval(c, script.c_str(), script.size(), "build.js",
                        JS_EVAL_TYPE_GLOBAL);
  if (JS_IsException(result)) {
    auto error = JS_GetException(c);
    auto msg = JS_ToCString(c, error);
    std::string reason = msg ? msg : "script error";
    if (msg)
      JS_FreeCString(c, msg);
    JS_FreeValue(c, error);
    throw std::runtime_error(reason);
  }
  if (!JS_IsString(result)) {
    JS_FreeValue(c, result);
    throw std::runtime_error("script must yield Markdown string");
  }
  size_t len = 0;
  auto str = JS_ToCStringLen(c, &len, result);
  if (!str) {
    JS_FreeValue(c, result);
    throw std::bad_alloc();
  }
  std::string out(str, len);
  JS_FreeCString(c, str);
  JS_FreeValue(c, result);
  return out;
}
void prepare_article(Document &);
Document compile(std::string markdown, const std::string &script,
                 const std::vector<Profile> &styles) {
  if (!script.empty())
    markdown = transform(markdown, script);
  std::istringstream lines(markdown);
  std::string line;
  Document doc;
  bool paragraph = false;
  bool first = true;
  while (std::getline(lines, line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    if (line.find_first_not_of(" \t") == std::string::npos) {
      paragraph = false;
      continue;
    }
    if (first && line == "@article") {
      doc.article = true;
      first = false;
      continue;
    }
    first = false;
    if (doc.article && line.starts_with("@") && !line.starts_with("@page ")) {
      doc.blocks.push_back({0, line});
      paragraph = false;
      continue;
    }
    if (line.starts_with("@page ")) {
      Profile p{};
      std::istringstream args(line.substr(6));
      std::string extra;
      if (!(args >> p.target.width >> p.target.height >> p.margin >>
            p.columns >> p.size) ||
          args >> extra)
        throw std::runtime_error(
            "expected @page width height margin columns size");
      doc.profiles.push_back(p);
      paragraph = false;
      continue;
    }
    auto n = line.find_first_not_of('#');
    if (n >= 1 && n <= 6 && n < line.size() && line[n] == ' ') {
      doc.blocks.push_back({static_cast<int>(n), line.substr(n + 1)});
      paragraph = false;
    } else {
      if (paragraph)
        doc.blocks.back().text += " " + line;
      else
        doc.blocks.push_back({0, line});
      paragraph = true;
    }
  }
  if (doc.article)
    prepare_article(doc);
  validate(doc);
  if (!styles.empty()) {
    // A stylesheet replaces a complete matching Markdown profile.
    std::erase_if(doc.profiles, [&](const Profile &original) {
      for (auto &p : styles)
        if (original.target == p.target)
          return true;
      return false;
    });
    doc.profiles.insert(doc.profiles.end(), styles.begin(), styles.end());
    validate(doc);
  }
  return doc;
}
} // namespace typiset
