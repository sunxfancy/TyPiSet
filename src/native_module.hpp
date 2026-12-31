#pragma once
#include <typiset/error.hpp>
#include <quickjs.h>
#include <memory>
#include <exception>
#include <stdexcept>
#include <string>

namespace typiset::js {
// Retain only the last native failure. Restore it only if that exact JS
// exception escapes the script. A caught exception must not taint later errors.
class NativeFailure {
    JSContext* context_;
    JSValue value_ = JS_UNDEFINED;
    std::exception_ptr exception_;

  public:
    explicit NativeFailure(JSContext* context) : context_(context) {
        JS_SetRuntimeOpaque(JS_GetRuntime(context_), this);
    }

    NativeFailure(const NativeFailure&) = delete;
    NativeFailure& operator=(const NativeFailure&) = delete;

    ~NativeFailure() {
        JS_SetRuntimeOpaque(JS_GetRuntime(context_), nullptr);
        JS_FreeValue(context_, value_);
    }

    static JSValue remember(JSContext* context) noexcept {
        auto* state = static_cast<NativeFailure*>(JS_GetRuntimeOpaque(JS_GetRuntime(context)));
        auto value = JS_GetException(context);
        if (state && JS_IsObject(value)) {
            JS_FreeValue(context, state->value_);
            state->value_ = JS_DupValue(context, value);
            state->exception_ = std::current_exception();
        }
        return JS_Throw(context, value);
    }

    void restore(JSValueConst value) const {
        if (exception_ && JS_IsObject(value) &&
            JS_VALUE_GET_PTR(value) == JS_VALUE_GET_PTR(value_)) {
            JS_FreeValue(context_, value);
            std::rethrow_exception(exception_);
        }
    }
};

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
        throw Error(ErrorCode::argument, "Expected string");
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
        throw Error(ErrorCode::argument, "Input too long");
    }
    return {raw, n};
}

inline int integer(JSContext* c, JSValueConst v) {
    int32_t n = 0;
    double raw = 0;
    if (!JS_IsNumber(v) || JS_ToInt32(c, &n, v) < 0 || JS_ToFloat64(c, &raw, v) < 0 || n != raw) {
        throw Error(ErrorCode::argument, "Expected integer");
    }
    return n;
}

} // namespace typiset::js
