#include <typiset/error.hpp>
#include "i18n.hpp"
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace typiset::i18n {
namespace {
const std::unordered_map<std::string, std::string> kEnglish{
    {"Theorem", "Theorem"},
    {"Lemma", "Lemma"},
    {"Corollary", "Corollary"},
    {"Proposition", "Proposition"},
    {"Assumption", "Assumption"},
    {"Definition", "Definition"},
    {"Example", "Example"},
    {"Remark", "Remark"},
    {"Proof", "Proof"},
    {"Algorithm", "Algorithm"},
    {"Table", "Table"},
    {"Figure", "Figure"},
    {"System", "System"},
    {"Chart", "Chart"},
    {"Plot", "Plot"},
    {"Measurement", "Measurement"},
    {"Conversion", "Conversion"},
    {"Reaction", "Reaction"},
    {"Flow", "Flow"},
    {"Listing", "Listing"},
    {"Schedule", "Schedule"},
    {"Timing", "Timing"},
    {"Sequence", "Sequence"},
    {"Circuit", "Circuit"},
    {"Sample", "Sample"},
    {"Input", "Input: "},
    {"Output", "Output: "},
    {"Equation", "Equation "},
    {"Mean", "Mean"},
    {"SampleSD", "Sample SD"},
    {"Median", "Median"},
    {"Range", "Range"},
    {"to", " to "},
    {"and", " and "},
    {"etAl", " et al."},
    {"listAnd", ", and "},
};

const std::unordered_map<std::string, std::string> kChinese{
    {"Theorem", "定理"},     {"Lemma", "引理"},       {"Corollary", "推论"},
    {"Proposition", "命题"}, {"Assumption", "假设"},  {"Definition", "定义"},
    {"Example", "例"},       {"Remark", "注"},        {"Proof", "证明"},
    {"Algorithm", "算法"},   {"Table", "表"},         {"Figure", "图"},
    {"System", "方程组"},    {"Chart", "图表"},       {"Plot", "函数图"},
    {"Measurement", "测量"}, {"Conversion", "换算"},  {"Reaction", "反应式"},
    {"Flow", "流程图"},      {"Listing", "代码清单"}, {"Schedule", "进度表"},
    {"Timing", "时序图"},    {"Sequence", "序列图"},  {"Circuit", "电路图"},
    {"Sample", "样本"},      {"Input", "输入："},     {"Output", "输出："},
    {"Equation", "公式 "},   {"Mean", "均值"},        {"SampleSD", "样本标准差"},
    {"Median", "中位数"},    {"Range", "范围"},       {"to", " 至 "},
    {"and", " 和 "},         {"etAl", " 等"},         {"listAnd", "、"},
};

bool chinese_locale(std::string_view locale) {
    return locale == "zh-CN";
}

const std::unordered_map<std::string, std::string>& catalog(std::string_view locale) {
    return chinese_locale(locale) ? kChinese : kEnglish;
}

bool ends_with(std::string_view text, std::string_view suffix) {
    return text.size() >= suffix.size() && text.substr(text.size() - suffix.size()) == suffix;
}

char lower(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}
} // namespace

std::string resolve_locale(std::string_view locale) {
    return chinese_locale(locale) ? "zh-CN" : "en";
}

std::string translate(std::string_view locale, std::string_view key) {
    const auto& local = catalog(locale);
    if (auto found = local.find(std::string(key)); found != local.end()) {
        return found->second;
    }
    if (auto found = kEnglish.find(std::string(key)); found != kEnglish.end()) {
        return found->second;
    }
    throw Error(ErrorCode::script, "Missing translation " + std::string(key));
}

std::string label(std::string_view locale, std::string_view name) {
    const auto& local = catalog(locale);
    if (auto found = local.find(std::string(name)); found != local.end()) {
        return found->second;
    }
    return std::string(name);
}

std::string heading(std::string_view locale, std::string_view reference, std::string_view title) {
    if (title.empty()) {
        return std::string(reference);
    }
    if (chinese_locale(locale)) {
        return std::string(reference) + "  " + std::string(title);
    }
    return std::string(reference) + ". " + std::string(title);
}

std::string academic_heading(std::string_view locale,
                             std::string_view reference,
                             std::string_view title,
                             bool proof) {
    if (chinese_locale(locale)) {
        std::string text = std::string(reference);
        if (!title.empty()) {
            text += "（" + std::string(title) + "）";
        }
        if (proof) {
            text += "：";
        }
        return text;
    }
    std::string text = std::string(reference);
    if (!title.empty()) {
        text += " (" + std::string(title) + ")";
    }
    return text + ".";
}

std::string step_reference(std::string_view locale, std::string_view reference, int step) {
    if (chinese_locale(locale)) {
        return std::string(reference) + " 第 " + std::to_string(step) + " 行";
    }
    return std::string(reference) + ", line " + std::to_string(step);
}

std::string join_list(std::string_view locale, const std::vector<std::string>& items) {
    if (chinese_locale(locale)) {
        std::string text;
        for (size_t i = 0; i < items.size(); ++i) {
            if (i) {
                text += "、";
            }
            text += items[i];
        }
        return text;
    }
    if (items.size() < 2) {
        return items.empty() ? std::string{} : items.front();
    }
    if (items.size() == 2) {
        return items[0] + " and " + items[1];
    }
    std::string text;
    for (size_t i = 0; i + 1 < items.size(); ++i) {
        if (i) {
            text += ", ";
        }
        text += items[i];
    }
    return text + translate(locale, "listAnd") + items.back();
}

std::string pluralize(std::string_view locale, std::string_view name) {
    if (chinese_locale(locale)) {
        return std::string(name);
    }
    if (ends_with(name, "sis")) {
        return std::string(name.substr(0, name.size() - 2)) + "es";
    }
    if (name.size() >= 2) {
        const char last = name.back();
        const char prev = lower(name[name.size() - 2]);
        if ((last == 'y' || last == 'Y') && prev != 'a' && prev != 'e' && prev != 'i' &&
            prev != 'o' && prev != 'u') {
            return std::string(name.substr(0, name.size() - 1)) + "ies";
        }
    }
    const std::string lowered = [&] {
        std::string text(name);
        for (char& c : text) {
            c = lower(c);
        }
        return text;
    }();
    if (ends_with(lowered, "s") || ends_with(lowered, "x") || ends_with(lowered, "z") ||
        ends_with(lowered, "ch") || ends_with(lowered, "sh")) {
        return std::string(name) + "es";
    }
    return std::string(name) + "s";
}

std::string author_list(std::string_view locale, const std::vector<std::string>& names) {
    if (names.empty()) {
        return {};
    }
    if (names.size() == 1) {
        return names[0];
    }
    if (names.size() == 2) {
        return names[0] + translate(locale, "and") + names[1];
    }
    return names[0] + translate(locale, "etAl");
}
} // namespace typiset::i18n
