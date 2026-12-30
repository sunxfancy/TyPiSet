#include "alignment_syntax.hpp"
#include "equation_syntax.hpp"
#include "image_syntax.hpp"
#include "host_grammar.hpp"
#include <typiset/syntax.hpp>
#include <quickjs.h>
#include <memory>

namespace typiset {
namespace {
using host::View;

struct Pending {};

struct Value {
    JSContext* ctx;
    JSValue v;

    Value(JSContext* c, JSValue value) : ctx(c), v(value) {
        if (JS_IsException(v)) {
            throw Pending{};
        }
    }

    Value(const Value&) = delete;
    Value& operator=(const Value&) = delete;

    Value(Value&& other) noexcept : ctx(other.ctx), v(other.release()) {}

    ~Value() {
        JS_FreeValue(ctx, v);
    }

    JSValue release() {
        auto result = v;
        v = JS_UNDEFINED;
        return result;
    }

    void set(const char* key, JSValue x) {
        if (JS_IsException(x) || JS_DefinePropertyValueStr(ctx, v, key, x, JS_PROP_C_W_E) < 0) {
            throw Pending{};
        }
    }

    void set(unsigned index, JSValue x) {
        if (JS_IsException(x) || JS_SetPropertyUint32(ctx, v, index, x) < 0) {
            throw Pending{};
        }
    }

    void str(const char* key, View text) {
        set(key, JS_NewStringLen(ctx, text.empty() ? "" : text.data(), text.size()));
    }
};

std::string string_arg(JSContext* c, JSValueConst v, size_t limit = 16 * 1024 * 1024) {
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

int integer(JSContext* c, JSValueConst v) {
    int32_t n = 0;
    double raw = 0;
    if (!JS_IsNumber(v) || JS_ToInt32(c, &n, v) < 0 || JS_ToFloat64(c, &raw, v) < 0 || n != raw) {
        throw std::invalid_argument("Expected integer");
    }
    return n;
}

JSValue protect(JSContext* c, auto fn) {
    try {
        return fn();
    } catch (const Pending&) {
        return JS_EXCEPTION;
    } catch (const syntax::Error& e) {
        JS_ThrowSyntaxError(c, "%s at byte %zu", e.what(), e.offset);
        auto error = JS_GetException(c);
        JS_SetPropertyStr(c, error, "offset", JS_NewInt32(c, static_cast<int>(e.offset)));
        return JS_Throw(c, error);
    } catch (const std::bad_alloc&) {
        return JS_ThrowOutOfMemory(c);
    } catch (const std::exception& e) {
        return JS_ThrowSyntaxError(c, "%s", e.what());
    }
}

JSValue attrs(JSContext* c, const host::Tag& tag) {
    Value obj(c, JS_NewObjectProto(c, JS_NULL));
    for (const auto& [k, v] : tag.attrs) {
        obj.str(k.c_str(), v);
    }
    return obj.release();
}

JSValue options(JSContext* c, host::Cursor cur) {
    Value out(c, JS_NewObject(c));
    Value pairs(c, JS_NewArray(c));
    cur.space();
    out.str("target", cur.command());
    unsigned id = 0;
    while (!cur.done()) {
        auto key = cur.scan(host::lower);
        if (key.empty()) {
            cur.fail("invalid option name");
        }
        cur.space();
        if (!cur.take("=")) {
            cur.fail("expected = after " + std::string(key));
        }
        cur.space();
        bool quote = cur.peek() == '\'' || cur.peek() == '"';
        auto value = quote ? cur.quoted()
                           : cur.scan([](char ch) { return ch != ' ' && ch != '\t' && ch != '='; });
        if (!quote && value.empty()) {
            cur.fail("expected a name or value");
        }
        if (!cur.done() && !cur.space()) {
            cur.fail("expected whitespace between options");
        }
        Value pair(c, JS_NewArray(c));
        pair.set(0U, JS_NewStringLen(c, key.data(), key.size()));
        pair.set(1U,
                 (!quote && value == "false") ? JS_FALSE
                                              : JS_NewStringLen(c, value.data(), value.size()));
        pairs.set(id++, pair.release());
    }
    if (!id) {
        cur.fail("expected @set command key=value");
    }
    out.set("pairs", pairs.release());
    return out.release();
}

enum Method { Header, Options, Tag, Inline, Image, ReadLabel, Label, StripComment, SplitAligned };

JSValue host_parse(JSContext* c, JSValueConst, int argc, JSValueConst* argv, int method) {
    return protect(c, [&]() -> JSValue {
        if (method == SplitAligned) {
            if (!argc) {
                throw std::invalid_argument("Missing aligned expression");
            }
            const auto input = string_arg(c, argv[0], 32768);
            const auto row = host::split_aligned(input);
            Value result(c, JS_NewObject(c));
            result.str("left", row.left);
            result.str("right", row.right);
            if (!row.label.empty()) {
                result.str("label", row.label);
            }
            result.set("numbered", JS_NewBool(c, row.numbered));
            return result.release();
        }
        if (method == StripComment) {
            if (!argc) {
                throw std::invalid_argument("Missing equation line");
            }
            const auto input = string_arg(c, argv[0]);
            const auto text = equation_line(input);
            return JS_NewStringLen(c, text.data(), text.size());
        }
        if (method == Label || method == ReadLabel) {
            if (!argc) {
                throw std::invalid_argument("Missing equation source");
            }
            const auto input = string_arg(c, argv[0]);
            const auto pos = equation_command(input, "label");
            if (method == Label) {
                return JS_NewBool(c, pos != View::npos);
            }
            if (pos == View::npos) {
                return JS_UNDEFINED;
            }
            const auto name = equation_argument(input, pos + 6).first;
            return JS_NewStringLen(c, name.data(), name.size());
        }
        if (argc < ((method == Header || method == Image) ? 2 : 3)) {
            throw std::invalid_argument("Missing host arguments");
        }
        auto input = string_arg(c, argv[0]);
        host::Cursor cur{input, integer(c, argv[1])};
        if (method == Options || method == Tag) {
            cur.pos = host::bytes(input, integer(c, argv[2]));
        }
        if (method == Options) {
            return options(c, cur);
        }
        if (method == Image) {
            const View line = input;
            const auto split = image_separator(line);
            if (split == line.npos) {
                cur.fail("expected ![caption](path)");
            }
            Value result(c, JS_NewObject(c));
            result.str("caption", line.substr(2, split - 2));
            result.str("imagePath", line.substr(split));
            return result.release();
        }
        if (method == Inline) {
            Value parts(c, JS_NewArray(c));
            unsigned index = 0;
            host::inline_parts(cur,
                               JS_ToBool(c, argv[2]) == 1,
                               [&](host::Part part, View text, const host::Tag& t) {
                                   if (index >= 100000) {
                                       cur.fail("too many inline spans");
                                   }
                                   Value obj(c, JS_NewObject(c));
                                   obj.str("text", text);
                                   switch (part) {
                                   case host::Part::element:
                                       obj.str("tag", t.name);
                                       obj.set("attrs", attrs(c, t));
                                       break;
                                   case host::Part::reference:
                                       obj.set("reference", JS_TRUE);
                                       break;
                                   case host::Part::math:
                                       obj.set("math", JS_TRUE);
                                       break;
                                   case host::Part::prose:
                                       break;
                                   }
                                   parts.set(index++, obj.release());
                               });
            return parts.release();
        }
        Value obj(c, JS_NewObject(c));
        if (method == Tag) {
            auto t = host::tag(cur);
            if (t.name.empty()) {
                return JS_NULL;
            }
            obj.str("name", t.name);
            obj.set("attributes", attrs(c, t));
            obj.set("close", JS_NewBool(c, t.close));
            obj.set("single", JS_NewBool(c, t.single));
            obj.set("end", JS_NewInt32(c, host::units(cur.source.substr(0, cur.pos))));
        } else {
            auto h = host::header(cur);
            obj.str("text", h.text);
            if (!h.name.empty()) {
                obj.str("name", h.name);
                obj.str("args", h.args);
                obj.str("indent", h.indent);
                obj.set("offset", JS_NewInt32(c, h.offset));
                obj.set("file", JS_NewBool(c, h.file));
                obj.set("fence", JS_NewBool(c, h.fence));
            }
        }
        return obj.release();
    });
}

JSValue add_rule(JSContext* c, JSValueConst self, int argc, JSValueConst* argv, int id) {
    return protect(c, [&]() -> JSValue {
        auto* g = static_cast<syntax::Grammar*>(JS_GetOpaque2(c, self, id));
        if (!g) {
            throw Pending{};
        }
        if (argc < 4 || argc > 36) {
            throw std::invalid_argument("Invalid rule");
        }
        int kind = integer(c, argv[0]);
        if (kind < 0 || kind > static_cast<int>(syntax::Kind::atom)) {
            throw std::invalid_argument("Unknown rule kind");
        }
        syntax::Rule rule{static_cast<syntax::Kind>(kind),
                          string_arg(c, argv[1], 64),
                          integer(c, argv[2]),
                          JS_ToBool(c, argv[3]) == 1};
        for (int i = 4; i < argc; ++i) {
            rule.pattern.push_back(string_arg(c, argv[i], 64));
        }
        return JS_NewInt32(c, g->add(std::move(rule)));
    });
}

JSValue parse_expression(JSContext* c, JSValueConst self, int argc, JSValueConst* argv, int id) {
    return protect(c, [&]() -> JSValue {
        auto* g = static_cast<syntax::Grammar*>(JS_GetOpaque2(c, self, id));
        if (!g) {
            throw Pending{};
        }
        if (argc != 1) {
            throw std::invalid_argument("Expected one expression");
        }
        auto terms = g->parse(string_arg(c, argv[0], 8192));
        Value result(c, JS_NewArray(c));
        unsigned i = 0;
        for (const auto& term : terms) {
            result.set(i++, JS_NewInt32(c, term.rule));
            result.set(i++,
                       term.rule < 0 ? JS_NewFloat64(c, term.number) : JS_NewUint32(c, term.arity));
        }
        return result.release();
    });
}

JSValue new_grammar(JSContext* c, JSValueConst, int, JSValueConst*, int id) {
    return protect(c, [&]() -> JSValue {
        Value obj(c, JS_NewObjectClass(c, id));
        auto g = std::make_unique<syntax::Grammar>();
        if (JS_SetOpaque(obj.v, g.get()) < 0) {
            throw Pending{};
        }
        g.release();
        obj.set("add", JS_NewCFunctionMagic(c, add_rule, "add", 4, JS_CFUNC_generic_magic, id));
        obj.set("parse",
                JS_NewCFunctionMagic(c, parse_expression, "parse", 1, JS_CFUNC_generic_magic, id));
        return obj.release();
    });
}

struct Entry {
    const char* name;
    int arity, method;
};

constexpr Entry methods[] = {{"readHeader", 2, Header},
                             {"readOptions", 3, Options},
                             {"readTag", 3, Tag},
                             {"splitAligned", 1, SplitAligned},
                             {"stripEquationComment", 1, StripComment},
                             {"hasEquationLabel", 1, Label},
                             {"readEquationLabel", 1, ReadLabel},
                             {"readImage", 2, Image},
                             {"scanInline", 3, Inline}};
} // namespace

int grammar_exports(JSContext* c, JSModuleDef* module, bool declare) {
    if (declare) {
        for (auto m : methods) {
            if (JS_AddModuleExport(c, module, m.name) < 0) {
                return -1;
            }
        }
        return JS_AddModuleExport(c, module, "newGrammar");
    }
    JSClassID id = 0;
    auto rt = JS_GetRuntime(c);
    JS_NewClassID(rt, &id);
    JSClassDef def{};
    def.class_name = "ExpressionGrammar";
    def.finalizer = [](JSRuntime*, JSValue v) {
        delete static_cast<syntax::Grammar*>(JS_GetOpaque(v, JS_GetClassID(v)));
    };
    if (JS_NewClass(rt, id, &def) < 0) {
        return -1;
    }
    for (auto m : methods) {
        auto value =
            JS_NewCFunctionMagic(c, host_parse, m.name, m.arity, JS_CFUNC_generic_magic, m.method);
        if (JS_SetModuleExport(c, module, m.name, value) < 0) {
            return -1;
        }
    }
    return JS_SetModuleExport(
        c,
        module,
        "newGrammar",
        JS_NewCFunctionMagic(
            c, new_grammar, "newGrammar", 0, JS_CFUNC_generic_magic, static_cast<int>(id)));
}
} // namespace typiset
