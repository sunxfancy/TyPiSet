#include "js_arguments.hpp"
#include "package_natives.hpp"
#include "bibliography.hpp"
#include "i18n.hpp"
#include "numeric.hpp"
#include "units.hpp"
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace typiset {
namespace {
using js::integer;
using js::Pending;
using js::string_arg;

double number(JSContext* c, JSValueConst v) {
    double raw = 0;
    if (!JS_IsNumber(v) || JS_ToFloat64(c, &raw, v) < 0) {
        throw std::invalid_argument("Expected number");
    }
    return raw;
}

bool boolean(JSContext* c, JSValueConst v) {
    return JS_ToBool(c, v) == 1;
}

std::string optional_string(JSContext* c,
                            int argc,
                            JSValueConst* argv,
                            int index,
                            std::string fallback = {},
                            size_t limit = 16 * 1024 * 1024) {
    if (index >= argc || JS_IsUndefined(argv[index]) || JS_IsNull(argv[index])) {
        return fallback;
    }
    return string_arg(c, argv[index], limit);
}

bool optional_bool(JSContext* c, int argc, JSValueConst* argv, int index) {
    return index < argc && !JS_IsUndefined(argv[index]) && !JS_IsNull(argv[index]) &&
           boolean(c, argv[index]);
}

JSValue protect(JSContext* c, auto fn) {
    try {
        return fn();
    } catch (const Pending&) {
        return JS_EXCEPTION;
    } catch (const std::bad_alloc&) {
        return JS_ThrowOutOfMemory(c);
    } catch (const std::exception& e) {
        return JS_ThrowSyntaxError(c, "%s", e.what());
    }
}

JSValue string_value(JSContext* c, std::string_view text) {
    return JS_NewStringLen(c, text.empty() ? "" : text.data(), text.size());
}

std::vector<std::string> string_list(JSContext* c, JSValueConst v) {
    if (!JS_IsArray(v)) {
        throw std::invalid_argument("Expected string array");
    }
    JSValue length = JS_GetPropertyStr(c, v, "length");
    const int n = integer(c, length);
    JS_FreeValue(c, length);
    if (n < 0 || n > 100000) {
        throw std::invalid_argument("Invalid array length");
    }
    std::vector<std::string> out;
    out.reserve(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) {
        JSValue item = JS_GetPropertyUint32(c, v, static_cast<uint32_t>(i));
        try {
            out.push_back(string_arg(c, item));
        } catch (...) {
            JS_FreeValue(c, item);
            throw;
        }
        JS_FreeValue(c, item);
    }
    return out;
}

std::vector<double> number_list(JSContext* c, JSValueConst v) {
    if (!JS_IsArray(v)) {
        throw std::invalid_argument("Expected number array");
    }
    JSValue length = JS_GetPropertyStr(c, v, "length");
    const int n = integer(c, length);
    JS_FreeValue(c, length);
    std::vector<double> out;
    for (int i = 0; i < n; ++i) {
        JSValue item = JS_GetPropertyUint32(c, v, static_cast<uint32_t>(i));
        try {
            out.push_back(number(c, item));
        } catch (...) {
            JS_FreeValue(c, item);
            throw;
        }
        JS_FreeValue(c, item);
    }
    return out;
}

std::string property_string(JSContext* c, JSValueConst object, const char* key) {
    JSValue value = JS_GetPropertyStr(c, object, key);
    if (JS_IsUndefined(value) || JS_IsNull(value)) {
        JS_FreeValue(c, value);
        return {};
    }
    try {
        auto text = string_arg(c, value);
        JS_FreeValue(c, value);
        return text;
    } catch (...) {
        JS_FreeValue(c, value);
        throw;
    }
}

std::vector<bib::Person> people_arg(JSContext* c, JSValueConst object, const char* key) {
    JSValue value = JS_GetPropertyStr(c, object, key);
    std::vector<bib::Person> people;
    if (JS_IsUndefined(value) || JS_IsNull(value)) {
        JS_FreeValue(c, value);
        return people;
    }
    if (!JS_IsArray(value)) {
        JS_FreeValue(c, value);
        throw std::invalid_argument("Expected people array");
    }
    JSValue length = JS_GetPropertyStr(c, value, "length");
    const int n = integer(c, length);
    JS_FreeValue(c, length);
    for (int i = 0; i < n; ++i) {
        JSValue item = JS_GetPropertyUint32(c, value, static_cast<uint32_t>(i));
        bib::Person person;
        person.family = property_string(c, item, "family");
        person.given = property_string(c, item, "given");
        person.suffix = property_string(c, item, "suffix");
        people.push_back(std::move(person));
        JS_FreeValue(c, item);
    }
    JS_FreeValue(c, value);
    return people;
}

bib::Record record_arg(JSContext* c, JSValueConst object) {
    if (!JS_IsObject(object)) {
        throw std::invalid_argument("Expected bibliography record");
    }
    bib::Record record;
    record.type = property_string(c, object, "type");
    record.key = property_string(c, object, "key");
    record.authors = property_string(c, object, "author");
    record.editors = property_string(c, object, "editor");
    record.people = people_arg(c, object, "people");
    record.editor_names = people_arg(c, object, "editorNames");
    record.family_names = [&] {
        JSValue value = JS_GetPropertyStr(c, object, "familyNames");
        if (JS_IsUndefined(value) || JS_IsNull(value)) {
            JS_FreeValue(c, value);
            return std::vector<std::string>{};
        }
        auto names = string_list(c, value);
        JS_FreeValue(c, value);
        return names;
    }();
    JSValue edited = JS_GetPropertyStr(c, object, "editedBook");
    record.edited_book = JS_ToBool(c, edited) == 1;
    JS_FreeValue(c, edited);
    JSPropertyEnum* props = nullptr;
    uint32_t count = 0;
    if (JS_GetOwnPropertyNames(c, &props, &count, object, JS_GPN_STRING_MASK | JS_GPN_ENUM_ONLY) <
        0) {
        throw Pending{};
    }
    for (uint32_t i = 0; i < count; ++i) {
        const char* name = JS_AtomToCString(c, props[i].atom);
        if (!name) {
            JS_FreePropertyEnum(c, props, count);
            throw Pending{};
        }
        JSValue value = JS_GetProperty(c, object, props[i].atom);
        if (JS_IsString(value)) {
            record.fields[name] = string_arg(c, value);
        }
        JS_FreeValue(c, value);
        JS_FreeCString(c, name);
    }
    JS_FreePropertyEnum(c, props, count);
    return record;
}

JSValue record_value(JSContext* c, const bib::Record& record) {
    JSValue object = JS_NewObject(c);
    auto set_str = [&](const char* key, const std::string& text) {
        JS_SetPropertyStr(c, object, key, string_value(c, text));
    };
    for (const auto& [key, value] : record.fields) {
        set_str(key.c_str(), value);
    }
    set_str("type", record.type);
    set_str("key", record.key);
    JS_SetPropertyStr(c, object, "editedBook", JS_NewBool(c, record.edited_book));
    auto set_people = [&](const char* key, const std::vector<bib::Person>& people) {
        JSValue array = JS_NewArray(c);
        for (uint32_t i = 0; i < people.size(); ++i) {
            JSValue person = JS_NewObject(c);
            JS_SetPropertyStr(c, person, "family", string_value(c, people[i].family));
            JS_SetPropertyStr(c, person, "given", string_value(c, people[i].given));
            JS_SetPropertyStr(c, person, "suffix", string_value(c, people[i].suffix));
            JS_SetPropertyUint32(c, array, i, person);
        }
        JS_SetPropertyStr(c, object, key, array);
    };
    set_people("people", record.people);
    set_people("editorNames", record.editor_names);
    JSValue names = JS_NewArray(c);
    for (uint32_t i = 0; i < record.family_names.size(); ++i) {
        JS_SetPropertyUint32(c, names, i, string_value(c, record.family_names[i]));
    }
    JS_SetPropertyStr(c, object, "familyNames", names);
    return object;
}

enum class Method {
    resolve_locale,
    translate,
    label,
    heading,
    academic_heading,
    step_reference,
    join_list,
    pluralize,
    author_list,
    parse_number,
    summarize,
    linear_axis,
    log_axis,
    category_scale,
    expand_spans,
    parse_unit,
    format_measurement,
    convert,
    read_ref,
    read_bib,
    format_bib,
    read_cite_style,
    cite,
    group_refs
};

struct NativeCall {
    JSContext* c;
    int argc;
    JSValueConst* argv;
    Method method;

    void need(int n) const {
        if (argc < n) {
            throw std::invalid_argument("Missing arguments");
        }
    }

    JSValue call_summarize() const {
        need(1);
        const auto sample = numeric::summarize(string_arg(c, argv[0]));
        JSValue object = JS_NewObject(c);
        JS_SetPropertyStr(c, object, "n", JS_NewInt32(c, sample.n));
        JS_SetPropertyStr(c, object, "mean", JS_NewFloat64(c, sample.mean));
        JS_SetPropertyStr(c, object, "deviation", JS_NewFloat64(c, sample.deviation));
        JS_SetPropertyStr(c, object, "median", JS_NewFloat64(c, sample.median));
        JS_SetPropertyStr(c, object, "low", JS_NewFloat64(c, sample.low));
        JS_SetPropertyStr(c, object, "high", JS_NewFloat64(c, sample.high));
        return object;
    }

    JSValue call_axis() const {
        need(3);
        JSValue object = JS_NewObject(c);
        JSValue ticks = JS_NewArray(c);
        if (method == Method::linear_axis) {
            const auto axis = numeric::linear_axis(
                number_list(c, argv[0]), integer(c, argv[1]), integer(c, argv[2]));
            JS_SetPropertyStr(c, object, "step", JS_NewFloat64(c, axis.step));
            JS_SetPropertyStr(c, object, "low", JS_NewInt32(c, axis.low));
            JS_SetPropertyStr(c, object, "high", JS_NewInt32(c, axis.high));
            for (uint32_t i = 0; i < axis.ticks.size(); ++i) {
                JSValue tick = JS_NewObject(c);
                JS_SetPropertyStr(c, tick, "value", JS_NewFloat64(c, axis.ticks[i].value));
                JS_SetPropertyStr(c, tick, "position", JS_NewInt32(c, axis.ticks[i].position));
                JS_SetPropertyUint32(c, ticks, i, tick);
            }
        } else {
            const auto axis = numeric::log_axis(
                number_list(c, argv[0]), integer(c, argv[1]), integer(c, argv[2]));
            JS_SetPropertyStr(c, object, "low", JS_NewFloat64(c, axis.low));
            JS_SetPropertyStr(c, object, "high", JS_NewFloat64(c, axis.high));
            JS_SetPropertyStr(c, object, "narrow", JS_NewBool(c, axis.narrow));
            for (uint32_t i = 0; i < axis.ticks.size(); ++i) {
                JSValue tick = JS_NewObject(c);
                JS_SetPropertyStr(c, tick, "value", JS_NewFloat64(c, axis.ticks[i].value));
                JS_SetPropertyStr(c, tick, "position", JS_NewInt32(c, axis.ticks[i].position));
                JS_SetPropertyUint32(c, ticks, i, tick);
            }
        }
        JS_SetPropertyStr(c, object, "ticks", ticks);
        return object;
    }

    JSValue call_category_scale() const {
        need(1);
        const auto scale = numeric::category_scale(number_list(c, argv[0]));
        JSValue object = JS_NewObject(c);
        JS_SetPropertyStr(c, object, "minimum", JS_NewFloat64(c, scale.minimum));
        JS_SetPropertyStr(c, object, "maximum", JS_NewFloat64(c, scale.maximum));
        JS_SetPropertyStr(c, object, "step", JS_NewFloat64(c, scale.step));
        JS_SetPropertyStr(c, object, "low", JS_NewInt32(c, scale.low));
        JS_SetPropertyStr(c, object, "high", JS_NewInt32(c, scale.high));
        return object;
    }

    JSValue call_expand_spans() const {
        need(1);
        if (!JS_IsArray(argv[0])) {
            throw std::invalid_argument("Expected table rows");
        }
        JSValue length = JS_GetPropertyStr(c, argv[0], "length");
        const int rows = integer(c, length);
        JS_FreeValue(c, length);
        std::vector<std::vector<std::string>> table;
        for (int r = 0; r < rows; ++r) {
            JSValue row = JS_GetPropertyUint32(c, argv[0], static_cast<uint32_t>(r));
            table.push_back(string_list(c, row));
            JS_FreeValue(c, row);
        }
        const auto expanded = numeric::expand_spans(table);
        JSValue out = JS_NewArray(c);
        for (uint32_t r = 0; r < expanded.size(); ++r) {
            JSValue row = JS_NewArray(c);
            for (uint32_t col = 0; col < expanded[r].size(); ++col) {
                JS_SetPropertyUint32(c, row, col, string_value(c, expanded[r][col]));
            }
            JS_SetPropertyUint32(c, out, r, row);
        }
        return out;
    }

    JSValue call_parse_unit() const {
        need(1);
        const auto unit = units::parse_unit(string_arg(c, argv[0], 120));
        JSValue object = JS_NewObject(c);
        JS_SetPropertyStr(c, object, "scale", JS_NewFloat64(c, unit.scale));
        JS_SetPropertyStr(c, object, "tex", string_value(c, unit.tex));
        JSValue dims = JS_NewArray(c);
        for (uint32_t i = 0; i < unit.dims.size(); ++i) {
            JS_SetPropertyUint32(c, dims, i, JS_NewInt32(c, unit.dims[i]));
        }
        JS_SetPropertyStr(c, object, "dims", dims);
        return object;
    }

    JSValue call_convert() const {
        need(1);
        const auto converted = units::convert(string_arg(c, argv[0], 512));
        JSValue object = JS_NewObject(c);
        JS_SetPropertyStr(c, object, "value", JS_NewFloat64(c, converted.value));
        JS_SetPropertyStr(c, object, "result", JS_NewFloat64(c, converted.result));
        JS_SetPropertyStr(c, object, "fromTex", string_value(c, converted.from_tex));
        JS_SetPropertyStr(c, object, "toTex", string_value(c, converted.to_tex));
        return object;
    }

    JSValue call_read_ref() const {
        need(1);
        const auto ref = bib::read_ref(string_arg(c, argv[0]));
        JSValue object = JS_NewObject(c);
        JS_SetPropertyStr(c, object, "key", string_value(c, ref.key));
        JS_SetPropertyStr(c, object, "entry", string_value(c, ref.entry));
        JS_SetPropertyStr(c, object, "text", string_value(c, ref.text));
        return object;
    }

    JSValue call_read_bib() const {
        need(1);
        const auto records = bib::read_bib(string_arg(c, argv[0]));
        JSValue array = JS_NewArray(c);
        for (uint32_t i = 0; i < records.size(); ++i) {
            JS_SetPropertyUint32(c, array, i, record_value(c, records[i]));
        }
        return array;
    }

    JSValue call_format_bib() const {
        need(2);
        const int mode = argc > 2 && !JS_IsUndefined(argv[2]) ? integer(c, argv[2]) : 0;
        const int style = argc > 3 && !JS_IsUndefined(argv[3]) ? integer(c, argv[3]) : 0;
        return string_value(
            c, bib::format_bib(record_arg(c, argv[0]), boolean(c, argv[1]), mode, style));
    }

    JSValue call_cite() const {
        need(4);
        const auto locale = argc > 4 ? string_arg(c, argv[4], 32) : std::string("en");
        return string_value(c,
                            bib::cite(record_arg(c, argv[0]),
                                      string_arg(c, argv[1], 32),
                                      string_arg(c, argv[2], 92),
                                      boolean(c, argv[3]),
                                      locale));
    }

    JSValue call_group_refs() const {
        need(2);
        std::map<std::string, std::string> labels;
        if (!JS_IsObject(argv[1])) {
            throw std::invalid_argument("Expected labels");
        }
        JSPropertyEnum* props = nullptr;
        uint32_t count = 0;
        if (JS_GetOwnPropertyNames(
                c, &props, &count, argv[1], JS_GPN_STRING_MASK | JS_GPN_ENUM_ONLY) < 0) {
            throw Pending{};
        }
        for (uint32_t i = 0; i < count; ++i) {
            const char* name = JS_AtomToCString(c, props[i].atom);
            JSValue value = JS_GetProperty(c, argv[1], props[i].atom);
            labels[name ? name : ""] = string_arg(c, value);
            JS_FreeValue(c, value);
            JS_FreeCString(c, name);
        }
        JS_FreePropertyEnum(c, props, count);
        const auto locale = argc > 2 ? string_arg(c, argv[2], 32) : std::string("en");
        std::vector<std::string> literal;
        if (argc > 3 && !JS_IsUndefined(argv[3]) && !JS_IsNull(argv[3])) {
            if (JS_IsArray(argv[3])) {
                literal = string_list(c, argv[3]);
            }
        }
        const auto groups =
            bib::group_references(string_arg(c, argv[0], 8192), labels, locale, literal);
        JSValue array = JS_NewArray(c);
        for (uint32_t g = 0; g < groups.size(); ++g) {
            JSValue marks = JS_NewArray(c);
            for (uint32_t i = 0; i < groups[g].marks.size(); ++i) {
                JSValue mark = JS_NewObject(c);
                JS_SetPropertyStr(c, mark, "id", string_value(c, groups[g].marks[i].id));
                JS_SetPropertyStr(c, mark, "shown", string_value(c, groups[g].marks[i].shown));
                JS_SetPropertyStr(c, mark, "rangeId", string_value(c, groups[g].marks[i].range_id));
                JS_SetPropertyStr(
                    c, mark, "rangeShown", string_value(c, groups[g].marks[i].range_shown));
                JS_SetPropertyUint32(c, marks, i, mark);
            }
            JS_SetPropertyUint32(c, array, g, marks);
        }
        return array;
    }

    JSValue invoke() const {
        switch (method) {
        case Method::resolve_locale:
            return string_value(c, i18n::resolve_locale(optional_string(c, argc, argv, 0, {}, 32)));
        case Method::translate:
            need(2);
            return string_value(c,
                                i18n::translate(optional_string(c, argc, argv, 0, {}, 32),
                                                string_arg(c, argv[1], 64)));
        case Method::label:
            need(2);
            return string_value(
                c,
                i18n::label(optional_string(c, argc, argv, 0, {}, 32), string_arg(c, argv[1], 64)));
        case Method::heading:
            need(2);
            return string_value(c,
                                i18n::heading(optional_string(c, argc, argv, 0, {}, 32),
                                              string_arg(c, argv[1], 256),
                                              optional_string(c, argc, argv, 2, {}, 4096)));
        case Method::academic_heading:
            need(2);
            return string_value(c,
                                i18n::academic_heading(optional_string(c, argc, argv, 0, {}, 32),
                                                       string_arg(c, argv[1], 256),
                                                       optional_string(c, argc, argv, 2, {}, 4096),
                                                       optional_bool(c, argc, argv, 3)));
        case Method::step_reference:
            need(3);
            return string_value(c,
                                i18n::step_reference(optional_string(c, argc, argv, 0, {}, 32),
                                                     string_arg(c, argv[1], 256),
                                                     integer(c, argv[2])));
        case Method::join_list:
            need(2);
            return string_value(c,
                                i18n::join_list(optional_string(c, argc, argv, 0, {}, 32),
                                                string_list(c, argv[1])));
        case Method::pluralize:
            need(2);
            return string_value(c,
                                i18n::pluralize(optional_string(c, argc, argv, 0, {}, 32),
                                                string_arg(c, argv[1], 128)));
        case Method::author_list:
            need(2);
            return string_value(c,
                                i18n::author_list(optional_string(c, argc, argv, 0, {}, 32),
                                                  string_list(c, argv[1])));
        case Method::parse_number:
            need(1);
            return JS_NewFloat64(c, numeric::parse_number(string_arg(c, argv[0], 128)));
        case Method::summarize:
            return call_summarize();
        case Method::linear_axis:
        case Method::log_axis:
            return call_axis();
        case Method::category_scale:
            return call_category_scale();
        case Method::expand_spans:
            return call_expand_spans();
        case Method::parse_unit:
            return call_parse_unit();
        case Method::format_measurement:
            need(1);
            return string_value(c, units::format_measurement(string_arg(c, argv[0], 256)));
        case Method::convert:
            return call_convert();
        case Method::read_ref:
            return call_read_ref();
        case Method::read_bib:
            return call_read_bib();
        case Method::format_bib:
            return call_format_bib();
        case Method::read_cite_style:
            need(1);
            return string_value(c, bib::read_cite_style(string_arg(c, argv[0], 64)));
        case Method::cite:
            return call_cite();
        case Method::group_refs:
            return call_group_refs();
        }
        throw std::invalid_argument("Unknown native method");
    }
};

JSValue dispatch(JSContext* c, JSValueConst, int argc, JSValueConst* argv, int code) {
    return protect(c,
                   [&]() { return NativeCall{c, argc, argv, static_cast<Method>(code)}.invoke(); });
}

struct Entry {
    const char* name;
    int arity;
    Method method;
};

constexpr Entry kMethods[] = {{"resolveLocale", 1, Method::resolve_locale},
                              {"translate", 2, Method::translate},
                              {"label", 2, Method::label},
                              {"heading", 2, Method::heading},
                              {"academicHeading", 2, Method::academic_heading},
                              {"stepReference", 3, Method::step_reference},
                              {"joinList", 2, Method::join_list},
                              {"pluralize", 2, Method::pluralize},
                              {"authorList", 2, Method::author_list},
                              {"parseNumber", 1, Method::parse_number},
                              {"summarize", 1, Method::summarize},
                              {"linearAxis", 3, Method::linear_axis},
                              {"logAxis", 3, Method::log_axis},
                              {"categoryScale", 1, Method::category_scale},
                              {"expandSpans", 1, Method::expand_spans},
                              {"parseUnit", 1, Method::parse_unit},
                              {"formatMeasurement", 1, Method::format_measurement},
                              {"convertUnits", 1, Method::convert},
                              {"readRef", 1, Method::read_ref},
                              {"readBib", 1, Method::read_bib},
                              {"formatBib", 2, Method::format_bib},
                              {"readCiteStyle", 1, Method::read_cite_style},
                              {"cite", 4, Method::cite},
                              {"groupRefs", 2, Method::group_refs}};
} // namespace

int package_exports(JSContext* c, JSModuleDef* module, bool declare) {
    for (auto m : kMethods) {
        if (declare) {
            if (JS_AddModuleExport(c, module, m.name) < 0) {
                return -1;
            }
            continue;
        }
        auto value = JS_NewCFunctionMagic(
            c, dispatch, m.name, m.arity, JS_CFUNC_generic_magic, static_cast<int>(m.method));
        if (JS_SetModuleExport(c, module, m.name, value) < 0) {
            return -1;
        }
    }
    return 0;
}
} // namespace typiset
