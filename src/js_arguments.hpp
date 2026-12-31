#pragma once
#include <quickjs.h>
#include <memory>
#include <stdexcept>
#include <string>

namespace typiset::js {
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
