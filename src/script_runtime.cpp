#include "incremental.hpp"
#include "compiler_internal.hpp"
#include "scripts.hpp"
#include "utf8.hpp"
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <quickjs.h>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <filesystem>
#include <typiset/typiset.hpp>

#if defined(TYPISET_WINDOWS_ICU)
#include <icu.h>
#elif defined(TYPISET_ICU)
#include <unicode/ustring.h>
#include <unicode/utrans.h>
#endif

namespace typiset {
struct ModuleHost {
    const std::vector<PackageSource>* packages;
    std::filesystem::path root;
};

static thread_local std::filesystem::path manuscript_root;

void set_manuscript_root(const std::filesystem::path& root) {
    manuscript_root = root;
}

static JSValue js_typiset_read(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv) {
    if (argc < 1) {
        return JS_EXCEPTION;
    }
    const char* path = JS_ToCString(ctx, argv[0]);
    if (!path) {
        return JS_EXCEPTION;
    }
    const auto* host = static_cast<const ModuleHost*>(JS_GetContextOpaque(ctx));
    std::string text;
    try {
        const auto& root = host && !host->root.empty() ? host->root : manuscript_root;
        text = !root.empty() ? read_manuscript_file(root, path) : std::string{};
        if (text.empty()) {
            throw std::runtime_error("manuscript file unavailable");
        }
    } catch (const std::exception& e) {
        JS_FreeCString(ctx, path);
        return JS_ThrowTypeError(ctx, "%s", e.what());
    }
    JS_FreeCString(ctx, path);
    return JS_NewString(ctx, text.c_str());
}

static const char* embedded_source(std::string_view name) {
    for (const auto& module : embedded_scripts) {
        if (name == module.name) {
            return module.source;
        }
    }
    return nullptr;
}

static const PackageSource* user_module(const ModuleHost* host, std::string_view name) {
    if (!host || !host->packages) {
        return nullptr;
    }
    for (const auto& package : *host->packages) {
        if (!package.bibliography && name == package.name) {
            return &package;
        }
    }
    return nullptr;
}

static JSModuleDef* load_module(JSContext* ctx, const char* name, void* opaque) {
    const char* source = embedded_source(name);
    size_t length = source ? std::strlen(source) : 0;
    if (!source) {
        if (auto* package = user_module(static_cast<ModuleHost*>(opaque), name)) {
            source = package->code.data();
            length = package->code.size();
        }
    }
    if (!source) {
        JS_ThrowReferenceError(ctx, "unknown module '%s'", name);
        return nullptr;
    }
    auto compiled =
        JS_Eval(ctx, source, length, name, JS_EVAL_TYPE_MODULE | JS_EVAL_FLAG_COMPILE_ONLY);
    if (JS_IsException(compiled)) {
        return nullptr;
    }
    auto* module = static_cast<JSModuleDef*>(JS_VALUE_GET_PTR(compiled));
    JS_FreeValue(ctx, compiled);
    return module;
}

static bool settle_jobs(JSContext* ctx) {
    auto* runtime = JS_GetRuntime(ctx);
    JSContext* job = nullptr;
    while (JS_IsJobPending(runtime)) {
        if (JS_ExecutePendingJob(runtime, &job) < 0) {
            return false;
        }
    }
    return true;
}

static JSValue module_namespace(JSContext* ctx, JSValue compiled) {
    if (JS_IsException(compiled)) {
        return compiled;
    }
    if (JS_ResolveModule(ctx, compiled) < 0) {
        JS_FreeValue(ctx, compiled);
        return JS_EXCEPTION;
    }
    auto* module = static_cast<JSModuleDef*>(JS_VALUE_GET_PTR(compiled));
    auto promise = JS_EvalFunction(ctx, compiled);
    if (JS_IsException(promise)) {
        return promise;
    }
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

static JSValue eval_module(JSContext* ctx, const char* name, const char* source, size_t length) {
    return module_namespace(
        ctx, JS_Eval(ctx, source, length, name, JS_EVAL_TYPE_MODULE | JS_EVAL_FLAG_COMPILE_ONLY));
}

static JSValue js_render(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv);
static JSValue js_load_package(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv);

int grammar_exports(JSContext*, JSModuleDef*, bool);

static JSValue js_pinyin_key(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv) {
    if (argc != 1 || !JS_IsString(argv[0])) {
        return JS_ThrowTypeError(ctx, "expected a sort key");
    }
#if defined(TYPISET_WINDOWS_ICU) || defined(TYPISET_ICU)
    size_t length = 0;
    const char* bytes = JS_ToCStringLen(ctx, &length, argv[0]);
    if (!bytes) {
        return JS_EXCEPTION;
    }
    auto release = [ctx](const char* p) {
        JS_FreeCString(ctx, p);
    };
    std::unique_ptr<const char, decltype(release)> owner(bytes, release);
    if (length > 4096) {
        return JS_ThrowRangeError(ctx, "pinyin sort key exceeds 4096 UTF-8 bytes");
    }
    try {
        // ICU transliterators are mutable. Never share one across threads.
        thread_local std::unique_ptr<UTransliterator, decltype(&utrans_close)> converter(
            nullptr, utrans_close);
        UErrorCode status = U_ZERO_ERROR;
        if (!converter) {
            constexpr UChar name[] = u"Han-Latin; Latin-ASCII";
            converter.reset(utrans_openU(name, -1, UTRANS_FORWARD, nullptr, 0, nullptr, &status));
            if (U_FAILURE(status) || !converter) {
                return JS_ThrowInternalError(ctx, "ICU Han-Latin data unavailable");
            }
        }
        const int32_t capacity = static_cast<int32_t>(length) * 8 + 32;
        std::vector<UChar> buffer(capacity);
        int32_t size = 0;
        u_strFromUTF8(buffer.data(), capacity, &size, bytes, static_cast<int32_t>(length), &status);
        int32_t end = size;
        utrans_transUChars(converter.get(), buffer.data(), &size, capacity, 0, &end, &status);
        if (U_FAILURE(status)) {
            return JS_ThrowRangeError(ctx, "cannot transliterate bibliography name");
        }
        std::string output(size * 3 + 1, '\0');
        int32_t written = 0;
        u_strToUTF8(output.data(),
                    static_cast<int32_t>(output.size()),
                    &written,
                    buffer.data(),
                    size,
                    &status);
        if (U_FAILURE(status)) {
            return JS_ThrowInternalError(ctx, "invalid transliteration");
        }
        return JS_NewStringLen(ctx, output.data(), written);
    } catch (...) {
        return JS_ThrowOutOfMemory(ctx);
    }
#else
    return JS_ThrowInternalError(ctx, "pinyin ordering requires ICU support in the compiler");
#endif
}

static int native_init(JSContext* ctx, JSModuleDef* module) {
    if (JS_SetModuleExport(
            ctx, module, "pinyinKey", JS_NewCFunction(ctx, js_pinyin_key, "pinyinKey", 1)) < 0) {
        return -1;
    }
    if (grammar_exports(ctx, module, false) < 0) {
        return -1;
    }
    if (package_exports(ctx, module, false) < 0) {
        return -1;
    }
    if (JS_SetModuleExport(
            ctx, module, "renderMath", JS_NewCFunction(ctx, js_render, "renderMath", 2)) < 0) {
        return -1;
    }
    return JS_SetModuleExport(
        ctx, module, "loadPackage", JS_NewCFunction(ctx, js_load_package, "loadPackage", 1));
}

static std::string package_id(const std::string& name) {
    if (!name.ends_with(".mjs")) {
        throw std::runtime_error(name + ": expected a .mjs package");
    }
    auto slash = name.find_last_of("/\\");
    auto file = slash == name.npos ? name : name.substr(slash + 1);
    auto stem = file.substr(0, file.size() - 4);
    if (stem.empty()) {
        throw std::runtime_error(name + ": expected a .mjs package");
    }
    return stem;
}

static JSValue js_render(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv) {
    if (argc != 2 || !JS_IsString(argv[0])) {
        return JS_ThrowTypeError(ctx, "expected a math request");
    }
    size_t len = 0;
    auto data = JS_ToCStringLen(ctx, &len, argv[0]);
    if (!data) {
        return JS_EXCEPTION;
    }
    try {
        if (len > 65536) {
            throw std::runtime_error("oversized math request");
        }
        auto output = render_math(std::string(data, len), JS_ToBool(ctx, argv[1]) == 1);
        JS_FreeCString(ctx, data);
        auto obj = JS_NewObject(ctx);
        auto& f = output.formula;
        JS_SetPropertyStr(ctx, obj, "width", JS_NewFloat64(ctx, f.width / 1000.));
        JS_SetPropertyStr(ctx, obj, "ascent", JS_NewFloat64(ctx, f.ascent / 1000.));
        JS_SetPropertyStr(ctx, obj, "descent", JS_NewFloat64(ctx, f.descent / 1000.));
        JS_SetPropertyStr(ctx, obj, "svg", JS_NewString(ctx, output.svg.c_str()));
        JS_SetPropertyStr(ctx, obj, "paths", JS_NewString(ctx, f.paths.c_str()));
        return obj;
    } catch (const std::exception& e) {
        JS_FreeCString(ctx, data);
        return JS_ThrowInternalError(ctx, "%s", e.what());
    }
}

static JSValue js_load_package(JSContext* ctx, JSValueConst, int argc, JSValueConst* argv) {
    if (argc != 1 || !JS_IsString(argv[0])) {
        return JS_ThrowTypeError(ctx, "expected a package source");
    }
    auto* host = static_cast<ModuleHost*>(JS_GetContextOpaque(ctx));
    const char* raw = JS_ToCString(ctx, argv[0]);
    if (!raw) {
        return JS_EXCEPTION;
    }
    std::string specifier(raw);
    JS_FreeCString(ctx, raw);
    const char* source = nullptr;
    size_t length = 0;
    if (specifier.starts_with("typiset:/packages/") && specifier.find("..") == std::string::npos) {
        source = embedded_source(specifier);
        if (source) {
            length = std::strlen(source);
        }
    }
    if (!source) {
        if (auto* package = user_module(host, specifier)) {
            source = package->code.data();
            length = package->code.size();
        }
    }
    if (!source) {
        return JS_ThrowReferenceError(ctx, "unknown package '%s'", specifier.c_str());
    }
    return eval_module(ctx, specifier.c_str(), source, length);
}

namespace {
// Own each temporary property until the native copy has succeeded. No JS values
// survive the build context, including on a malformed package result.
class Field {
    JSContext* ctx;
    JSValue value;

  public:
    Field(JSContext* context, JSValue owned) : ctx(context), value(owned) {}

    Field(const Field&) = delete;
    Field& operator=(const Field&) = delete;

    ~Field() {
        JS_FreeValue(ctx, value);
    }

    Field operator[](unsigned i) const {
        return Field(ctx, JS_GetPropertyUint32(ctx, value, i));
    }

    int integer() const {
        int32_t v = 0;
        double raw = 0;
        if (!JS_IsNumber(value) || JS_ToInt32(ctx, &v, value) < 0 ||
            JS_ToFloat64(ctx, &raw, value) < 0 || raw != v) {
            throw std::runtime_error("invalid IR integer");
        }
        return v;
    }

    unsigned count(unsigned limit) const {
        if (!JS_IsArray(value)) {
            throw std::runtime_error("expected IR array");
        }
        int n = Field(ctx, JS_GetPropertyStr(ctx, value, "length")).integer();
        if (n < 0 || static_cast<unsigned>(n) > limit) {
            throw std::runtime_error("invalid IR array length");
        }
        return static_cast<unsigned>(n);
    }

    std::string text(size_t& remaining) const {
        if (!JS_IsString(value)) {
            throw std::runtime_error("expected IR string");
        }
        size_t len = 0;
        const char* data = JS_ToCStringLen(ctx, &len, value);
        if (!data) {
            throw std::bad_alloc();
        }
        auto release = [this](const char* p) {
            JS_FreeCString(ctx, p);
        };
        std::unique_ptr<const char, decltype(release)> owner(data, release);
        if (len > remaining) {
            throw std::runtime_error("expanded document exceeds IR budget");
        }
        remaining -= len;
        return std::string(data, len);
    }
};

Appearance read_style(const Field& fields, unsigned& budget) {
    const unsigned count = fields.count(5 + 6 * 256);
    if (count < 5 || (count - 5) % 6 || (count - 5) / 6 > budget) {
        throw std::runtime_error("invalid IR style");
    }
    budget -= (count - 5) / 6;
    Appearance css;
    css.size = fields[0].integer();
    css.face = fields[1].integer();
    css.inset = fields[2].integer();
    css.color = fields[3].integer();
    css.firstIndent = fields[4].integer();
    for (unsigned i = 5; i < count; i += 6) {
        css.append_rule({{fields[i].integer(),
                          fields[i + 1].integer(),
                          fields[i + 2].integer(),
                          fields[i + 3].integer()},
                         {static_cast<CssDeclaration::Property>(fields[i + 4].integer()),
                          fields[i + 5].integer()}});
    }
    return css;
}

DocumentIR read_ir(const Field& result, SourceCache* source) {
    DocumentIR ir;
    size_t remaining = 32 * 1024 * 1024;
    unsigned budget = 262144;
    auto nodes = result[0];
    const unsigned count = nodes.count(200000);
    ir.nodes.reserve(count);
    for (unsigned i = 0; i < count; ++i) {
        auto fields = nodes[i];
        auto& node = ir.nodes.emplace_back();
        node.parent = static_cast<NodeId>(fields[0].integer());
        if (i) {
            if (node.parent >= i) {
                throw std::runtime_error("invalid IR parent");
            }
            ir.nodes[node.parent].children.push_back(i);
        }
        node.tag = fields[1].text(remaining);
        node.text = fields[2].text(remaining);
        node.inline_element = fields[3].integer() != 0;
        auto attrs = fields[4];
        const unsigned n = attrs.count(2048);
        if (n % 2) {
            throw std::runtime_error("invalid IR attribute");
        }
        for (unsigned j = 0; j < n; j += 2) {
            node.attributes.emplace_back(attrs[j].text(remaining), attrs[j + 1].text(remaining));
        }
        node.css = read_style(fields[5], budget);
    }
    auto flow = result[1];
    const unsigned lines = flow.count(200000);
    remaining = 16 * 1024 * 1024;
    ir.flow.reserve(lines);
    for (unsigned i = 0; i < lines; ++i) {
        auto row = flow[i];
        auto& line = ir.flow.emplace_back();
        line.node = static_cast<NodeId>(row[0].integer());
        line.sourceLine = static_cast<unsigned>(row[3].integer());
        line.prefix = row[1].text(remaining);
        auto content = row[2].text(remaining);
        if (!line.node || ir.nodes.at(line.node).text != content) {
            line.payload = std::move(content);
        } else if (source && line.prefix.empty() && row.count(5) == 5) {
            const auto& node = ir.nodes.at(line.node);
            if (node.tag == "p" && node.children.empty() && node.attributes.empty()) {
                source->prose.emplace(row[4].integer(), line.node);
            }
        }
    }
    return ir;
}
} // namespace

DocumentIR transform(const std::string& input,
                     const std::string& css,
                     const std::string& script,
                     const std::vector<PackageSource>& packages,
                     const std::filesystem::path& root,
                     SourceCache* source) {
    std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> rt(JS_NewRuntime(), JS_FreeRuntime);
    if (!rt) {
        throw std::bad_alloc();
    }
    // Compilation holds source, XML and flow simultaneously. The input cap of
    // 16 MiB bounds this allowance at 192 MiB, independent of page count.
    JS_SetMemoryLimit(rt.get(), 64 * 1024 * 1024 + 8 * input.size());
    int budget = 10000;
    JS_SetInterruptHandler(
        rt.get(), [](JSRuntime*, void* p) -> int { return --*static_cast<int*>(p) <= 0; }, &budget);
    std::unique_ptr<JSContext, decltype(&JS_FreeContext)> ctx(JS_NewContext(rt.get()),
                                                              JS_FreeContext);
    auto c = ctx.get();
    if (!c) {
        throw std::bad_alloc();
    }
    auto global = JS_GetGlobalObject(c);
    JS_SetPropertyStr(c, global, "markdown", JS_NewStringLen(c, input.data(), input.size()));
    if (!root.empty() || !manuscript_root.empty()) {
        JS_SetPropertyStr(c, global, "typisetRead", JS_NewCFunction(c, js_typiset_read, "typisetRead", 1));
    }
    JS_FreeValue(c, global);
    ModuleHost host{&packages, root};
    JS_SetContextOpaque(c, &host);
    JS_SetModuleLoaderFunc(rt.get(), nullptr, load_module, &host);
    auto* native = JS_NewCModule(c, "typiset:native", native_init);
    if (!native) {
        throw std::bad_alloc();
    }
    if (grammar_exports(c, native, true) < 0) {
        throw std::bad_alloc();
    }
    if (package_exports(c, native, true) < 0) {
        throw std::bad_alloc();
    }
    JS_AddModuleExport(c, native, "pinyinKey");
    JS_AddModuleExport(c, native, "renderMath");
    JS_AddModuleExport(c, native, "loadPackage");
    auto fail = [&](const std::string& origin) {
        auto error = JS_GetException(c);
        auto msg = JS_ToCString(c, error);
        std::string reason = msg ? msg : "script error";
        if (msg) {
            JS_FreeCString(c, msg);
        }
        JS_FreeValue(c, error);
        throw std::runtime_error(origin + ": " + reason);
    };
    const char* entry = embedded_source("typiset:/tools/dsl.mjs");
    if (!entry) {
        throw std::runtime_error("cannot initialize math API");
    }
    auto dsl = eval_module(c, "typiset:/tools/dsl.mjs", entry, std::strlen(entry));
    if (JS_IsException(dsl)) {
        fail("dsl.mjs");
    }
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
    for (auto& package : packages) {
        if (package.bibliography) {
            // The bibliography is data. Never evaluate its contents as package code.
            auto text = JS_NewStringLen(c, package.code.data(), package.code.size());
            if (JS_IsException(text)) {
                fail(package.name);
            }
            auto value = JS_Call(c, add, JS_UNDEFINED, 1, &text);
            JS_FreeValue(c, text);
            if (JS_IsException(value)) {
                fail(package.name);
            }
            JS_FreeValue(c, value);
            continue;
        }
        auto id = package_id(package.name);
        JSValue args[] = {JS_NewString(c, id.c_str()), JS_NewString(c, package.name.c_str())};
        auto registered = JS_Call(c, define, JS_UNDEFINED, 2, args);
        JS_FreeValue(c, args[0]);
        JS_FreeValue(c, args[1]);
        if (JS_IsException(registered)) {
            fail(package.name);
        }
        JS_FreeValue(c, registered);
    }
    auto raw = script.empty()
                   ? JS_NewStringLen(c, input.data(), input.size())
                   : JS_Eval(c, script.c_str(), script.size(), "build.js", JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(raw)) {
        fail("build.js");
    }
    JSValue args[] = {raw, JS_NewStringLen(c, css.data(), css.size())};
    auto result = JS_Call(c, expand, JS_UNDEFINED, 2, args);
    JS_FreeValue(c, args[1]);
    JS_FreeValue(c, expand);
    JS_FreeValue(c, define);
    JS_FreeValue(c, add);
    JS_FreeValue(c, dsl);
    JS_FreeValue(c, raw);
    if (JS_IsException(result)) {
        fail("document");
    }
    return read_ir(Field(c, result), source);
}
} // namespace typiset
