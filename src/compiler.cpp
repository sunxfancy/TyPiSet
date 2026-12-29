#include "grapheme.hpp"
#include "scripts.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <quickjs.h>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <typiset/typiset.hpp>
namespace typiset {
struct ModuleHost {
  const std::vector<PackageSource> *packages;
};
static const char *embedded_source(std::string_view name) {
  for (const auto &module : embedded_scripts)
    if (name == module.name)
      return module.source;
  return nullptr;
}
static const PackageSource *user_module(const ModuleHost *host,
                                        std::string_view name) {
  if (!host || !host->packages)
    return nullptr;
  for (const auto &package : *host->packages)
    if (!package.bibliography && name == package.name)
      return &package;
  return nullptr;
}
static JSModuleDef *load_module(JSContext *ctx, const char *name, void *opaque) {
  const char *source = embedded_source(name);
  size_t length = source ? std::strlen(source) : 0;
  if (!source) {
    if (auto *package = user_module(static_cast<ModuleHost *>(opaque), name)) {
      source = package->code.data();
      length = package->code.size();
    }
  }
  if (!source) {
    JS_ThrowReferenceError(ctx, "unknown module '%s'", name);
    return nullptr;
  }
  auto compiled = JS_Eval(ctx, source, length, name,
                          JS_EVAL_TYPE_MODULE | JS_EVAL_FLAG_COMPILE_ONLY);
  if (JS_IsException(compiled))
    return nullptr;
  auto *module = static_cast<JSModuleDef *>(JS_VALUE_GET_PTR(compiled));
  JS_FreeValue(ctx, compiled);
  return module;
}
static bool settle_jobs(JSContext *ctx) {
  auto *runtime = JS_GetRuntime(ctx);
  JSContext *job = nullptr;
  while (JS_IsJobPending(runtime))
    if (JS_ExecutePendingJob(runtime, &job) < 0)
      return false;
  return true;
}
static JSValue module_namespace(JSContext *ctx, JSValue compiled) {
  if (JS_IsException(compiled))
    return compiled;
  if (JS_ResolveModule(ctx, compiled) < 0) {
    JS_FreeValue(ctx, compiled);
    return JS_EXCEPTION;
  }
  auto *module = static_cast<JSModuleDef *>(JS_VALUE_GET_PTR(compiled));
  auto promise = JS_EvalFunction(ctx, compiled);
  if (JS_IsException(promise))
    return promise;
  if (!settle_jobs(ctx)) {
    JS_FreeValue(ctx, promise);
    return JS_EXCEPTION;
  }
  if (JS_IsPromise(promise)) {
    auto state = JS_PromiseState(ctx, promise);
    if (state == JS_PROMISE_PENDING) {
      JS_FreeValue(ctx, promise);
      return JS_ThrowInternalError(ctx, "async modules are not supported");
    }
    if (state == JS_PROMISE_REJECTED) {
      auto error = JS_PromiseResult(ctx, promise);
      JS_FreeValue(ctx, promise);
      return JS_Throw(ctx, error);
    }
  }
  JS_FreeValue(ctx, promise);
  return JS_GetModuleNamespace(ctx, module);
}
static JSValue eval_module(JSContext *ctx, const char *name, const char *source,
                           size_t length) {
  return module_namespace(
      ctx, JS_Eval(ctx, source, length, name,
                   JS_EVAL_TYPE_MODULE | JS_EVAL_FLAG_COMPILE_ONLY));
}
static JSValue js_render(JSContext *ctx, JSValueConst, int argc,
                         JSValueConst *argv);
static JSValue js_load_package(JSContext *ctx, JSValueConst, int argc,
                               JSValueConst *argv);
static int native_init(JSContext *ctx, JSModuleDef *module) {
  if (JS_SetModuleExport(ctx, module, "renderMath",
                         JS_NewCFunction(ctx, js_render, "renderMath", 2)) < 0)
    return -1;
  return JS_SetModuleExport(ctx, module, "loadPackage",
                            JS_NewCFunction(ctx, js_load_package, "loadPackage",
                                            1));
}
static std::string package_id(const std::string &name) {
  if (!name.ends_with(".mjs"))
    throw std::runtime_error(name + ": expected a .mjs package");
  auto slash = name.find_last_of("/\\");
  auto file = slash == name.npos ? name : name.substr(slash + 1);
  auto stem = file.substr(0, file.size() - 4);
  if (stem.empty())
    throw std::runtime_error(name + ": expected a .mjs package");
  return stem;
}
static JSValue js_render(JSContext *ctx, JSValueConst, int argc,
                         JSValueConst *argv) {
  if (argc != 2 || !JS_IsString(argv[0]))
    return JS_ThrowTypeError(ctx, "expected a math request");
  size_t len = 0;
  auto data = JS_ToCStringLen(ctx, &len, argv[0]);
  if (!data)
    return JS_EXCEPTION;
  try {
    if (len > 65536)
      throw std::runtime_error("oversized math request");
    auto output =
        render_math(std::string(data, len), JS_ToBool(ctx, argv[1]) == 1);
    JS_FreeCString(ctx, data);
    auto obj = JS_NewObject(ctx);
    auto &f = output.formula;
    JS_SetPropertyStr(ctx, obj, "width", JS_NewFloat64(ctx, f.width / 1000.));
    JS_SetPropertyStr(ctx, obj, "ascent", JS_NewFloat64(ctx, f.ascent / 1000.));
    JS_SetPropertyStr(ctx, obj, "descent",
                      JS_NewFloat64(ctx, f.descent / 1000.));
    JS_SetPropertyStr(ctx, obj, "svg", JS_NewString(ctx, output.svg.c_str()));
    JS_SetPropertyStr(ctx, obj, "paths", JS_NewString(ctx, f.paths.c_str()));
    return obj;
  } catch (const std::exception &e) {
    JS_FreeCString(ctx, data);
    return JS_ThrowInternalError(ctx, "%s", e.what());
  }
}
static JSValue js_load_package(JSContext *ctx, JSValueConst, int argc,
                               JSValueConst *argv) {
  if (argc != 1 || !JS_IsString(argv[0]))
    return JS_ThrowTypeError(ctx, "expected a package source");
  auto *host = static_cast<ModuleHost *>(JS_GetContextOpaque(ctx));
  const char *raw = JS_ToCString(ctx, argv[0]);
  if (!raw)
    return JS_EXCEPTION;
  std::string specifier(raw);
  JS_FreeCString(ctx, raw);
  const char *source = nullptr;
  size_t length = 0;
  if (specifier.starts_with("typiset:/packages/") &&
      specifier.find("..") == std::string::npos) {
    source = embedded_source(specifier);
    if (source)
      length = std::strlen(source);
  }
  if (!source) {
    if (auto *package = user_module(host, specifier)) {
      source = package->code.data();
      length = package->code.size();
    }
  }
  if (!source)
    return JS_ThrowReferenceError(ctx, "unknown package '%s'",
                                  specifier.c_str());
  return eval_module(ctx, specifier.c_str(), source, length);
}
static std::string transform(const std::string &input, const std::string &css,
                             const std::string &script,
                             const std::vector<PackageSource> &packages) {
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
  ModuleHost host{&packages};
  JS_SetContextOpaque(c, &host);
  JS_SetModuleLoaderFunc(rt.get(), nullptr, load_module, &host);
  auto *native = JS_NewCModule(c, "typiset:native", native_init);
  if (!native)
    throw std::bad_alloc();
  JS_AddModuleExport(c, native, "renderMath");
  JS_AddModuleExport(c, native, "loadPackage");
  auto fail = [&](const std::string &origin) {
    auto error = JS_GetException(c);
    auto msg = JS_ToCString(c, error);
    std::string reason = msg ? msg : "script error";
    if (msg)
      JS_FreeCString(c, msg);
    JS_FreeValue(c, error);
    throw std::runtime_error(origin + ": " + reason);
  };
  const char *entry = embedded_source("typiset:/tools/dsl.mjs");
  if (!entry)
    throw std::runtime_error("cannot initialize math API");
  auto dsl = eval_module(c, "typiset:/tools/dsl.mjs", entry, std::strlen(entry));
  if (JS_IsException(dsl))
    fail("dsl.mjs");
  auto define = JS_GetPropertyStr(c, dsl, "definePackage");
  auto add = JS_GetPropertyStr(c, dsl, "addBibliography");
  auto expand = JS_GetPropertyStr(c, dsl, "expandDocument");
  if (JS_IsException(define) || JS_IsException(add) || JS_IsException(expand)) {
    JS_FreeValue(c, define);
    JS_FreeValue(c, add);
    JS_FreeValue(c, expand);
    JS_FreeValue(c, dsl);
    fail("dsl.mjs");
  }
  for (auto &package : packages) {
    if (package.bibliography) {
      // The bibliography is data. Never evaluate its contents as package code.
      auto text = JS_NewStringLen(c, package.code.data(), package.code.size());
      if (JS_IsException(text))
        fail(package.name);
      auto value = JS_Call(c, add, JS_UNDEFINED, 1, &text);
      JS_FreeValue(c, text);
      if (JS_IsException(value))
        fail(package.name);
      JS_FreeValue(c, value);
      continue;
    }
    auto id = package_id(package.name);
    JSValue args[] = {JS_NewString(c, id.c_str()),
                      JS_NewString(c, package.name.c_str())};
    auto registered = JS_Call(c, define, JS_UNDEFINED, 2, args);
    JS_FreeValue(c, args[0]);
    JS_FreeValue(c, args[1]);
    if (JS_IsException(registered))
      fail(package.name);
    JS_FreeValue(c, registered);
  }
  auto raw = script.empty() ? JS_NewStringLen(c, input.data(), input.size())
                            : JS_Eval(c, script.c_str(), script.size(),
                                      "build.js", JS_EVAL_TYPE_GLOBAL);
  if (JS_IsException(raw))
    fail("build.js");
  JSValue args[] = {raw, JS_NewStringLen(c, css.data(), css.size())};
  auto result = JS_Call(c, expand, JS_UNDEFINED, 2, args);
  JS_FreeValue(c, args[1]);
  JS_FreeValue(c, expand);
  JS_FreeValue(c, define);
  JS_FreeValue(c, add);
  JS_FreeValue(c, dsl);
  JS_FreeValue(c, raw);
  if (JS_IsException(result))
    fail("document");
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
Raster read_figure(const std::filesystem::path &, const std::string &,
                   size_t &);
void prepare_math(Document &);
void prepare_article(Document &, bool);
using FontPaths = std::vector<std::filesystem::path>;
std::vector<FontResource> subset_fonts(const FontPaths &,
                                       const std::set<unsigned> &, int,
                                       std::set<std::vector<unsigned>>);
static void embed_fonts(Document &doc, FontPaths paths,
                        const FontPaths &boldFonts,
                        const FontPaths &italicFonts) {
  std::set<unsigned> points, bold, italic;
  std::set<std::vector<unsigned>> groups[4];
  bool required = !paths.empty() || !boldFonts.empty() || !italicFonts.empty();
  for (auto &b : doc.blocks) {
    required = required || non_ascii(b.text);
    // Match the typesetter's block defaults, then apply inline byte ranges.
    const auto base =
        b.appearance.face ? Face(b.appearance.face)
        : (b.role == Role::tableHead || b.level ||
           b.component.style == NodeStyle::heading)
            ? Face::bold
        : (b.component.style == NodeStyle::emphasis ||
           b.role == Role::affiliation || b.role == Role::keywords)
            ? Face::italic
            : Face::roman;
    auto span = b.appearance.spans.begin();
    for (auto [pos, end] : grapheme_ranges(b.text)) {
      while (span != b.appearance.spans.end() && int(pos) >= span->end)
        ++span;
      auto face = span != b.appearance.spans.end() && int(pos) >= span->start
                      ? Face(span->face)
                      : base;
      std::vector<unsigned> cluster;
      while (pos < end) {
        auto cp = next_utf8(b.text, pos);
        if (cp == 0xad)
          cp = '-';
        if (cp < 32 || cp == 0x200b || format_control(cp))
          continue;
        points.insert(cp);
        if (end > pos || !cluster.empty())
          cluster.push_back(cp);
        if (face == Face::bold && !boldFonts.empty())
          bold.insert(cp);
        if (face == Face::italic && !italicFonts.empty())
          italic.insert(cp);
      }
      if (cluster.size() > 1) {
        groups[0].insert(cluster);
        if ((face == Face::bold && !boldFonts.empty()) ||
            (face == Face::italic && !italicFonts.empty()))
          groups[int(face)].insert(std::move(cluster));
      }
    }
  }
  if (!required || points.empty())
    return;
  if (paths.empty()) {
    if (const auto *env = std::getenv("TYPISET_FONT"); env && *env)
      paths.emplace_back(env);
    else {
      const char *candidates[] = {
#ifdef _WIN32
          "C:/Windows/Fonts/NotoSerifSC-VF.ttf",
          "C:/Windows/Fonts/NotoSansSC-VF.ttf",
          "C:/Windows/Fonts/simsun.ttc",
          "C:/Windows/Fonts/arial.ttf",
#elif defined(__APPLE__)
          "/Library/Fonts/NotoSerifSC.ttf",
          "/Library/Fonts/NotoSansSC.ttf",
          "/System/Library/Fonts/Supplemental/Arial.ttf",
#else
          "/usr/share/fonts/truetype/noto/NotoSerifSC-Regular.ttf",
          "/usr/share/fonts/truetype/noto/NotoSansSC-Regular.ttf",
          "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
          "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
#endif
      };
      for (auto p : candidates)
        if (std::filesystem::is_regular_file(p))
          paths.emplace_back(p);
    }
  }
  if (paths.empty())
    throw std::runtime_error(
        "Unicode text needs --font FILE.ttf or TYPISET_FONT");
  doc.fonts = subset_fonts(paths, points, 0, std::move(groups[0]));
  for (auto &font : subset_fonts(boldFonts, bold, 2, std::move(groups[2])))
    doc.fonts.push_back(std::move(font));
  for (auto &font : subset_fonts(italicFonts, italic, 3, std::move(groups[3])))
    doc.fonts.push_back(std::move(font));
}
Document compile(std::string markdown, const std::string &script,
                 const Stylesheet &sheet, const std::filesystem::path &root,
                 const std::vector<PackageSource> &packages,
                 const FontPaths &fonts, const FontPaths &boldFonts,
                 const FontPaths &italicFonts) {
  const auto &styles = sheet.pages;
  if (markdown.starts_with("\xef\xbb\xbf"))
    markdown.erase(0, 3);
  for (size_t pos = 0; pos < markdown.size();)
    next_utf8(markdown, pos);
  if (markdown.find_first_of("\x1d\x1e\x02\x03\x04\x05\x06\x07\x08") !=
      std::string::npos)
    throw std::runtime_error("reserved input character");
  if (non_ascii(markdown) || !sheet.css.empty() ||
      markdown.find('<') != markdown.npos || !script.empty() ||
      !packages.empty() || markdown.find('@') != markdown.npos ||
      markdown.find(":::") != markdown.npos ||
      markdown.find("[#") != markdown.npos)
    markdown = transform(markdown, sheet.css, script, packages);
  std::istringstream lines(markdown);
  std::string line;
  Document doc;
  bool paragraph = false;
  bool first = true, table = false, chinese = false;
  int figure = 0;
  size_t remaining = 8 * 1024 * 1024;
  while (std::getline(lines, line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    Appearance look;
    if (line.starts_with('\x1d')) {
      auto end = line.find('\t');
      std::istringstream fields(line.substr(1, end - 1));
      if (end == line.npos || !(fields >> look.size >> look.face >>
                                look.inset >> look.color >> look.firstIndent))
        throw std::runtime_error("invalid style");
      line.erase(0, end + 1);
    }
    if (line.size() < 2 || line.front() != '|' || line.back() != '|')
      table = false;
    if (line.find_first_not_of(" \t") == std::string::npos) {
      paragraph = false;
      continue;
    }
    if (first && (line == "@article" || line == "@article zh-CN")) {
      chinese = line == "@article zh-CN";
      doc.article = true;
      first = false;
      continue;
    }
    first = false;
    // Only the trusted QuickJS adapter can emit a component record.
    if (line.starts_with('\x1e')) {
      std::istringstream record(line.substr(1));
      std::string type, indent;
      Block b{};
      b.appearance = look;
      auto &meta = b.component;
      if (!std::getline(record, type, '\t') ||
          !std::getline(record, meta.command, '\t') ||
          !std::getline(record, meta.anchor, '\t') ||
          !std::getline(record, indent, '\t') ||
          !std::getline(record, b.text) || indent.size() != 1)
        throw std::runtime_error("invalid component record");
      meta.indent = indent.front() - '0';
      if (type == "heading")
        meta.style = NodeStyle::heading;
      else if (type == "emphasis")
        meta.style = NodeStyle::emphasis;
      else if (type == "step")
        meta.style = NodeStyle::step;
      else if (type == "equation")
        meta.style = NodeStyle::equation;
      else if (type == "aligned")
        meta.style = NodeStyle::aligned;
      else if (type == "code")
        meta.style = NodeStyle::code;
      else if (type == "drawing")
        meta.style = NodeStyle::drawing;
      else if (type == "thead" || type == "tr") {
        const auto sep = b.text.find('\t');
        if (sep == b.text.npos)
          throw std::runtime_error("missing table metadata");
        meta.grid = b.text.substr(0, sep);
        b.text.erase(0, sep + 1);
        b.role = type == "thead" ? Role::tableHead : Role::tableRow;
      } else if (type == "image") {
        std::istringstream fields(b.text);
        std::string path, options, caption;
        if (!std::getline(fields, path, '\t') ||
            !std::getline(fields, options, '\t') ||
            !std::getline(fields, caption))
          throw std::runtime_error("missing image parameters");
        int x, y, w, h;
        std::istringstream settings(options);
        std::string extra;
        if (!(settings >> meta.widthPercent >> meta.captionTop >>
              meta.panelIndex >> meta.panelCount >> x >> y >> w >> h) ||
            settings >> extra)
          throw std::runtime_error("invalid image parameters");
        b.image = read_figure(root, path, remaining);
        if (x || y || w || h) {
          auto &src = b.image;
          if (x < 0 || y < 0 || w < 1 || h < 1 || x > src.width - w ||
              y > src.height - h)
            throw std::runtime_error("crop exceeds source dimensions: " + path);
          Raster cropped{w, h, {}};
          cropped.rgb.reserve(3ULL * w * h);
          for (int row = 0; row < h; ++row)
            cropped.rgb.append(src.rgb, 3ULL * ((y + row) * src.width + x),
                               3ULL * w);
          remaining += src.rgb.size() - cropped.rgb.size();
          src = std::move(cropped);
        }
        b.text = std::move(caption);
        b.role = Role::figure;
        if (meta.panelIndex <= 1)
          ++figure;
      } else if (type != "text")
        throw std::runtime_error("unsupported component node");
      doc.blocks.push_back(std::move(b));
      paragraph = false;
      continue;
    }
    if (line.starts_with("![") && line.ends_with(')') &&
        line.find("](") != line.npos) {
      auto at = line.find("](");
      Block b{0,
              (chinese ? "图 " : "Figure ") + std::to_string(++figure) +
                  (chinese ? "  " : ". ") + line.substr(2, at - 2),
              Role::figure};
      b.image = read_figure(root, line.substr(at + 2, line.size() - at - 3),
                            remaining);
      doc.blocks.push_back(std::move(b));
      paragraph = false;
      continue;
    }
    if (line.starts_with('|') && line.ends_with('|') &&
        std::count(line.begin(), line.end(), '|') >= 3) {
      if (!table) {
        std::string sep;
        if (!std::getline(lines, sep))
          throw std::runtime_error("missing table separator");
        if (sep.ends_with('\r'))
          sep.pop_back();
        if (!sep.starts_with('|') || !sep.ends_with('|') ||
            sep.find_first_not_of("-| ") != sep.npos ||
            std::count(sep.begin(), sep.end(), '|') !=
                std::count(line.begin(), line.end(), '|'))
          throw std::runtime_error("expected |---|---| table separator");
        for (size_t pos = 1; pos < sep.size();) {
          auto end = sep.find('|', pos);
          if (std::count(sep.begin() + pos, sep.begin() + end, '-') < 3)
            throw std::runtime_error("invalid table separator");
          pos = end + 1;
        }
      }
      doc.blocks.push_back({0, line, table ? Role::tableRow : Role::tableHead});
      table = true;
      paragraph = false;
      continue;
    }
    if (line.starts_with("$$") || line.starts_with("\\[")) {
      std::string end = line.starts_with("$$") ? "$$" : "\\]";
      std::string math = line.substr(0, line.find_last_not_of(" \t") + 1);
      while (math.size() <= 2 || !math.ends_with(end)) {
        if (!std::getline(lines, line))
          throw std::runtime_error("unclosed display formula");
        if (line.ends_with('\r'))
          line.pop_back();
        math += " " + line.substr(0, line.find_last_not_of(" \t") + 1);
      }
      doc.blocks.push_back({0, math});
      doc.blocks.back().appearance = look;
      paragraph = false;
      continue;
    }
    if (doc.article && line.starts_with("@") && !line.starts_with("@page ")) {
      doc.blocks.push_back({0, line});
      doc.blocks.back().appearance = look;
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
      doc.blocks.back().appearance = look;
      paragraph = false;
    } else {
      if (paragraph)
        doc.blocks.back().text += " " + line;
      else {
        doc.blocks.push_back({0, line});
        doc.blocks.back().appearance = look;
      }
      paragraph = true;
    }
  }
  if (doc.article)
    prepare_article(doc, chinese);
  // Bound source data before asking the math renderer to allocate paths.
  size_t textBytes = 0;
  for (const auto &block : doc.blocks) {
    textBytes += block.text.size();
    if (textBytes > 8 * 1024 * 1024 || doc.blocks.size() > 100000 ||
        block.text.find('\x01') != std::string::npos)
      throw std::runtime_error("invalid source block or document too large");
  }
  prepare_math(doc);
  for (auto &b : doc.blocks) {
    if (b.text.find_first_of("\x02\x03\x04\x05\x06\x07\x08") == b.text.npos)
      continue;
    std::string clean;
    int face = 0, begin = 0;
    int linkStart = -1;
    std::string target;
    for (size_t i = 0; i < b.text.size(); ++i) {
      char c = b.text[i];
      if (c == 2 && !face && i + 1 < b.text.size()) {
        face = b.text[++i] - '0';
        begin = int(clean.size());
      } else if (c == 3 && face) {
        b.appearance.spans.push_back({begin, int(clean.size()), face});
        face = 0;
      } else if (c == 4 || c == 7) {
        // Target/key markers are independent of inline face changes.
        const auto end = b.text.find(char(c + 1), i + 1);
        if (end == b.text.npos || end <= i + 1 || end - i - 1 > 96)
          throw std::runtime_error("invalid reference target");
        auto id = b.text.substr(i + 1, end - i - 1);
        if (c == 7) {
          if (!b.component.anchor.empty())
            throw std::runtime_error("multiple block anchors");
          b.component.anchor = std::move(id);
        } else {
          if (linkStart >= 0)
            throw std::runtime_error("nested link");
          target = std::move(id);
          linkStart = int(clean.size());
        }
        i = end;
      } else if (c == 6) {
        if (linkStart < 0)
          throw std::runtime_error("unexpected link end");
        b.links.push_back({linkStart, int(clean.size()), std::move(target)});
        linkStart = -1;
      } else
        clean += c;
    }
    if (linkStart >= 0)
      throw std::runtime_error("unclosed link");
    if (face)
      throw std::runtime_error("unclosed inline style");
    b.text = std::move(clean);
  }
  embed_fonts(doc, fonts, boldFonts, italicFonts);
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
