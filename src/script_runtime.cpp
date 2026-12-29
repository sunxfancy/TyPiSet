#include "compiler_internal.hpp"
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
    const std::vector<PackageSource>* packages;
};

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

static int native_init(JSContext* ctx, JSModuleDef* module) {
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

std::string transform(const std::string& input,
                      const std::string& css,
                      const std::string& script,
                      const std::vector<PackageSource>& packages) {
    std::unique_ptr<JSRuntime, decltype(&JS_FreeRuntime)> rt(JS_NewRuntime(), JS_FreeRuntime);
    if (!rt) {
        throw std::bad_alloc();
    }
    JS_SetMemoryLimit(rt.get(), 64 * 1024 * 1024);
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
    JS_FreeValue(c, global);
    ModuleHost host{&packages};
    JS_SetContextOpaque(c, &host);
    JS_SetModuleLoaderFunc(rt.get(), nullptr, load_module, &host);
    auto* native = JS_NewCModule(c, "typiset:native", native_init);
    if (!native) {
        throw std::bad_alloc();
    }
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
    if (len > 16 * 1024 * 1024) {
        JS_FreeCString(c, str);
        JS_FreeValue(c, result);
        throw std::runtime_error("expanded document exceeds 16 MiB");
    }
    std::string out(str, len);
    JS_FreeCString(c, str);
    JS_FreeValue(c, result);
    return out;
}
} // namespace typiset
