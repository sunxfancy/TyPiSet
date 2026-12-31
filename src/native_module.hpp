#pragma once
#include <quickjs.h>
#include <memory>
#include <stdexcept>
#include <string>

namespace typiset::js {
// QuickJS declares the export names before it initializes the module.
// Both passes must walk the same method tables.
enum class ExportPhase { declare, initialize };

template <class Method> struct Entry {
    const char* name;
    int arity;
    Method method;
};

struct Exports {
    JSContext* context;
    JSModuleDef* module;
    ExportPhase phase;

    int function(const char* name, int arity, JSCFunction* callback) const {
        if (phase == ExportPhase::declare) {
            return JS_AddModuleExport(context, module, name);
        }
        return JS_SetModuleExport(
            context, module, name, JS_NewCFunction(context, callback, name, arity));
    }

    int magic(const char* name, int arity, JSCFunctionMagic* callback, int code) const {
        if (phase == ExportPhase::declare) {
            return JS_AddModuleExport(context, module, name);
        }
        auto value =
            JS_NewCFunctionMagic(context, callback, name, arity, JS_CFUNC_generic_magic, code);
        return JS_SetModuleExport(context, module, name, value);
    }

    int methods(const auto& table, JSCFunctionMagic* callback) const {
        for (const auto& entry : table) {
            if (magic(entry.name, entry.arity, callback, static_cast<int>(entry.method)) < 0) {
                return -1;
            }
        }
        return 0;
    }
};

int grammar_exports(const Exports& exports);
int package_exports(const Exports& exports);

struct Pending {};

inline std::string string_arg(JSContext* c, JSValueConst v, size_t limit = 16 * 1024 * 1024) {
    if (!JS_IsString(v)) {
        throw std::invalid_argument("Expected string");
    }
    size_t n = 0;
    auto raw = JS_ToCStringLen(c, &n, v);
    if (!raw) {
        throw Pending{};
    }
    auto release = [c](const char* text) {
        JS_FreeCString(c, text);
    };
    std::unique_ptr<const char, decltype(release)> text(raw, release);
    if (n > limit) {
        throw std::invalid_argument("Input too long");
    }
    return {raw, n};
}

inline int integer(JSContext* c, JSValueConst v) {
    int32_t n = 0;
    double raw = 0;
    if (!JS_IsNumber(v) || JS_ToInt32(c, &n, v) < 0 || JS_ToFloat64(c, &raw, v) < 0 || n != raw) {
        throw std::invalid_argument("Expected integer");
    }
    return n;
}

} // namespace typiset::js
