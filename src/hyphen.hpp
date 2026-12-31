#pragma once
#include "../third_party/hyphen/en_us.hpp"
#include <typiset/typiset.hpp>
#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace typiset::engine {
inline int extra(const Appearance& style, int property, int fallback = 0);
inline void german_mark(std::string_view word, unsigned char* output);
void romance_mark(std::string_view word, unsigned char* output);
void set_shape_options(bool disable_ligatures, const char* language);
} // namespace typiset::engine

namespace typiset::english {
constexpr bool letter(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

// Liang patterns overlay scores at letter boundaries. The highest score
// wins; odd scores allow a break. Zero denotes a missing child, not the root.
class Dictionary {
    struct Node {
        std::array<unsigned, 27> children{};
        std::array<unsigned char, 14> scores{};
        bool terminal = false;
    };

    std::vector<Node> nodes{1};

    static unsigned index(char c) {
        return c == '.' ? 26 : c - 'a';
    }

  public:
    Dictionary() {
        unsigned node = 0;
        size_t length = 0;
        std::array<unsigned char, 14> weights{};
        for (char c : std::string_view(patterns)) {
            if (c == ' ') {
                // Digits inside the pattern belong to the complete match, not its prefixes.
                nodes[node].terminal = true;
                nodes[node].scores = weights;
                weights.fill(0);
                node = 0;
                length = 0;
            } else if (c >= '0' && c <= '9') {
                weights[length] = static_cast<unsigned char>(c - '0');
            } else {
                auto next = nodes[node].children[index(c)];
                if (!next) {
                    next = static_cast<unsigned>(nodes.size());
                    nodes[node].children[index(c)] = next;
                    nodes.emplace_back();
                }
                node = next;
                ++length;
            }
        }
    }

    void mark(std::string_view word, unsigned char* output) const {
        if (word.empty() || word.size() > 64 || !letter(word.front()) ||
            !std::all_of(
                word.begin() + 1, word.end(), [](char c) { return c >= 'a' && c <= 'z'; })) {
            return;
        }
        std::string padded = ".";
        padded.append(word);
        if (padded[1] < 'a') {
            padded[1] += 'a' - 'A';
        }
        padded += '.';
        std::array<unsigned char, 68> scores{};
        for (size_t i = 0; i < padded.size(); ++i) {
            unsigned node = 0;
            for (size_t j = i; j < padded.size(); ++j) {
                node = nodes[node].children[index(padded[j])];
                if (!node) {
                    break;
                }
                if (!nodes[node].terminal) {
                    continue;
                }
                for (size_t k = 0; k <= j - i + 1; ++k) {
                    scores[i + k] = std::max(scores[i + k], nodes[node].scores[k]);
                }
            }
        }
        for (size_t i = 2; i + 3 <= word.size(); ++i) {
            output[i] = scores[i + 1] % 2;
        }
        std::string_view list = exceptions;
        while (!list.empty()) {
            auto token = list.substr(0, list.find(' '));
            list.remove_prefix(token.size() + 1);
            size_t n = 0;
            for (char c : token) {
                if (c == '-') {
                    continue;
                }
                if (c != padded[n + 1]) {
                    n = 0;
                    break;
                }
                ++n;
            }
            if (n != word.size()) {
                continue;
            }
            std::fill_n(output, word.size(), 0);
            n = 0;
            for (char c : token) {
                if (c == '-') {
                    output[n] = 1;
                } else {
                    ++n;
                }
            }
            break;
        }
    }
};

// Return source-byte boundaries. Only plain words are eligible. Avoid
// modifying an identifier, a URL, an inline formula or a linked label.
inline std::vector<unsigned char> opportunities(const Block& b) {
    std::vector<unsigned char> marks;
    if (!b.appearance.hyphens || b.component.style == NodeStyle::code) {
        return marks;
    }
    marks.resize(b.text.size() + 1);
    int locale = 1;
    for (const auto& rule : b.appearance.rules) {
        if (static_cast<int>(rule.declaration.property) == 47) {
            locale = rule.declaration.value;
        }
    }
    size_t link = 0;
    std::string_view text = b.text;
    auto unit = [&](size_t at) -> size_t {
        const unsigned char c = static_cast<unsigned char>(text[at]);
        if (c < 0x80) {
            return 1;
        }
        if ((c & 0xE0) == 0xC0 && at + 1 < text.size()) {
            return 2;
        }
        return 1;
    };
    auto latin = [&](size_t at) {
        if (letter(text[at])) {
            return true;
        }
        if ((locale != 6 && locale != 7) || unit(at) != 2 ||
            static_cast<unsigned char>(text[at]) != 0xC3 || at + 1 >= text.size()) {
            return false;
        }
        const unsigned char d = static_cast<unsigned char>(text[at + 1]);
        return d >= 0x80 && d <= 0xBF && d != 0x97 && d != 0xB7;
    };
    for (size_t i = 0; i < text.size();) {
        if (!latin(i)) {
            i += unit(i);
            continue;
        }
        const size_t begin = i;
        bool plain = true;
        size_t letters = 0;
        while (i < text.size() && latin(i)) {
            if (letters > 0 && text[i] >= 'A' && text[i] <= 'Z') {
                plain = false;
            }
            i += unit(i);
            ++letters;
        }
        if (!plain || letters < 5 || i - begin > 64) {
            continue;
        }
        if (begin) {
            size_t prev = begin - 1;
            while (prev > 0 && (static_cast<unsigned char>(text[prev]) & 0xC0) == 0x80) {
                --prev;
            }
            if (latin(prev) ||
                (unit(prev) == 1 && std::string_view(" ([{\"'").find(text[prev]) == text.npos)) {
                continue;
            }
        }
        if (i < text.size() && latin(i)) {
            continue;
        }
        if (i < text.size() && unit(i) == 1 &&
            std::string_view(" )]}\"'.,:;!?").find(text[i]) == text.npos) {
            continue;
        }
        if (i + 1 < text.size() && text[i] == '.' && letter(text[i + 1])) {
            continue;
        }
        while (link < b.links.size() && size_t(b.links[link].end) <= begin) {
            ++link;
        }
        if (link < b.links.size() && size_t(b.links[link].start) < i) {
            continue;
        }
        if (locale == 5) {
            engine::german_mark(text.substr(begin, i - begin), marks.data() + begin);
        } else if (locale == 6 || locale == 7 || locale == 9 || locale == 10 || locale == 11 ||
                   locale == 16 || locale == 22) {
            engine::romance_mark(text.substr(begin, i - begin), marks.data() + begin);
        } else {
            static const Dictionary dict;
            dict.mark(text.substr(begin, i - begin), marks.data() + begin);
        }
    }
    return marks;
}
} // namespace typiset::english

// Extra CSS properties travel in v14 style-rule records. IDs 40+ have no
// Appearance slot, so old manuscripts keep the same wire bytes.
namespace typiset::engine {
enum Extra : int {
    protrusion = 54,
    expansion = 55,
    tracking = 56,
    extra_kern = 57,
    ligatures = 58,
    locale = 59,
    page_color = 60,
    show_frame = 61,
    include_head = 62,
    include_foot = 63,
    margin_par = 64,
    opacity = 65,
    twoside = 66,
    series_step = 67,
    figure_height = 68,
    figure_total_height = 69,
    figure_scale = 70,
    caption_margin = 71,
    caption_align = 72,
    fontset = 73,
    blend = 74,
    mask = 75,
    reverse_notes = 76,
    show_crop = 77,
    no_margin_par = 78,
    microtype = 79,
    figure_width = 80,
    figure_height_percent = 81,
    caption_style = 82,
    figure_origin_align = 83,
    caption_font = 84
};

inline int extra(const Appearance& style, int property, int fallback) {
    int value = fallback;
    bool found = false;
    for (const auto& rule : style.rules) {
        if (static_cast<int>(rule.declaration.property) == property) {
            value = rule.declaration.value;
            found = true;
        }
    }
    return found ? value : fallback;
}

inline void set_extra(Appearance& style, int property, int value) {
    for (auto& rule : style.rules) {
        if (static_cast<int>(rule.declaration.property) == property) {
            rule.declaration.value = value;
            return;
        }
    }
    StyleRule rule{};
    rule.declaration.property = static_cast<CssDeclaration::Property>(property);
    rule.declaration.value = value;
    style.rules.push_back(rule);
}

inline int locale_id(std::string_view tag) {
    std::string lower(tag);
    for (char& c : lower) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c + 32);
        }
        if (c == '_') {
            c = '-';
        }
    }
    if (lower == "en" || lower == "en-us" || lower == "english" || lower == "american") {
        return 1;
    }
    if (lower == "en-gb" || lower == "en-uk" || lower == "british" || lower == "ukenglish") {
        return 2;
    }
    if (lower == "zh" || lower == "zh-cn" || lower == "zh-hans" || lower == "chinese") {
        return 3;
    }
    if (lower == "zh-tw" || lower == "zh-hant") {
        return 4;
    }
    if (lower == "de" || lower == "de-de" || lower == "german" || lower == "ngerman") {
        return 5;
    }
    if (lower == "fr" || lower == "fr-fr" || lower == "french" || lower == "francais") {
        return 6;
    }
    if (lower == "es" || lower == "es-es" || lower == "spanish") {
        return 7;
    }
    if (lower == "ja" || lower == "ja-jp" || lower == "japanese") {
        return 8;
    }
    if (lower == "it" || lower == "italian") {
        return 9;
    }
    if (lower == "pt" || lower == "pt-br" || lower == "pt-pt" || lower == "portuguese") {
        return 10;
    }
    if (lower == "nl" || lower == "nl-nl" || lower == "dutch") {
        return 11;
    }
    if (lower == "ru" || lower == "ru-ru" || lower == "russian") {
        return 12;
    }
    if (lower == "ar" || lower == "ar-sa" || lower == "arabic") {
        return 13;
    }
    if (lower == "pl" || lower == "pl-pl" || lower == "polish") {
        return 14;
    }
    if (lower == "sv" || lower == "sv-se" || lower == "swedish") {
        return 15;
    }
    if (lower == "ca" || lower == "ca-es" || lower == "catalan") {
        return 16;
    }
    if (lower == "cs" || lower == "cs-cz" || lower == "czech") {
        return 17;
    }
    if (lower == "da" || lower == "da-dk" || lower == "danish") {
        return 18;
    }
    if (lower == "fi" || lower == "fi-fi" || lower == "finnish") {
        return 19;
    }
    if (lower == "hu" || lower == "hu-hu" || lower == "hungarian" || lower == "magyar") {
        return 20;
    }
    if (lower == "tr" || lower == "tr-tr" || lower == "turkish") {
        return 21;
    }
    if (lower == "ro" || lower == "ro-ro" || lower == "romanian") {
        return 22;
    }
    if (lower == "nb" || lower == "no" || lower == "nb-no" || lower == "norwegian" ||
        lower == "norsk") {
        return 23;
    }
    if (lower == "uk" || lower == "uk-ua" || lower == "ukrainian") {
        return 24;
    }
    if (lower == "el" || lower == "el-gr" || lower == "greek") {
        return 25;
    }
    if (lower == "he" || lower == "he-il" || lower == "hebrew") {
        return 26;
    }
    if (lower == "sk" || lower == "sk-sk" || lower == "slovak") {
        return 27;
    }
    if (lower == "hr" || lower == "hr-hr" || lower == "croatian") {
        return 28;
    }
    if (lower == "bg" || lower == "bg-bg" || lower == "bulgarian") {
        return 29;
    }
    if (lower == "sl" || lower == "sl-si" || lower == "slovenian") {
        return 30;
    }
    if (lower == "lt" || lower == "lt-lt" || lower == "lithuanian") {
        return 31;
    }
    if (lower == "lv" || lower == "lv-lv" || lower == "latvian") {
        return 32;
    }
    if (lower == "et" || lower == "et-ee" || lower == "estonian") {
        return 33;
    }
    if (lower == "is" || lower == "is-is" || lower == "icelandic") {
        return 34;
    }
    if (lower == "id" || lower == "id-id" || lower == "indonesian") {
        return 35;
    }
    if (lower == "vi" || lower == "vi-vn" || lower == "vietnamese") {
        return 36;
    }
    if (lower == "ga" || lower == "ga-ie" || lower == "irish") {
        return 37;
    }
    if (lower == "cy" || lower == "cy-gb" || lower == "welsh") {
        return 38;
    }
    if (lower == "eu" || lower == "eu-es" || lower == "basque") {
        return 39;
    }
    if (lower == "gl" || lower == "gl-es" || lower == "galician") {
        return 40;
    }
    if (lower == "af" || lower == "af-za" || lower == "afrikaans") {
        return 41;
    }
    if (lower == "sr" || lower == "sr-rs" || lower == "serbian") {
        return 42;
    }
    return 0;
}

inline const char* locale_tag(int id) {
    switch (id) {
    case 2:
        return "en-GB";
    case 3:
        return "zh-CN";
    case 4:
        return "zh-TW";
    case 5:
        return "de";
    case 6:
        return "fr";
    case 7:
        return "es";
    case 8:
        return "ja";
    case 9:
        return "it";
    case 10:
        return "pt";
    case 11:
        return "nl";
    case 12:
        return "ru";
    case 13:
        return "ar";
    case 14:
        return "pl";
    case 15:
        return "sv";
    case 16:
        return "ca";
    case 17:
        return "cs";
    case 18:
        return "da";
    case 19:
        return "fi";
    case 20:
        return "hu";
    case 21:
        return "tr";
    case 22:
        return "ro";
    case 23:
        return "nb";
    case 24:
        return "uk";
    case 25:
        return "el";
    case 26:
        return "he";
    case 27:
        return "sk";
    case 28:
        return "hr";
    case 29:
        return "bg";
    case 30:
        return "sl";
    case 31:
        return "lt";
    case 32:
        return "lv";
    case 33:
        return "et";
    case 34:
        return "is";
    case 35:
        return "id";
    case 36:
        return "vi";
    case 37:
        return "ga";
    case 38:
        return "cy";
    case 39:
        return "eu";
    case 40:
        return "gl";
    case 41:
        return "af";
    case 42:
        return "sr";
    default:
        return "en";
    }
}

inline const char* caption_word(int id, std::string_view kind) {
    struct Row {
        const char* figure;
        const char* table;
        const char* abstract_;
        const char* keywords;
        const char* references;
        const char* appendix;
        const char* theorem;
    };

    static constexpr Row rows[] = {
        {"Figure", "Table", "Abstract.  ", "Keywords: ", "References", "Appendix", "Theorem"},
        {"Figure", "Table", "Abstract.  ", "Keywords: ", "References", "Appendix", "Theorem"},
        {"Figure", "Table", "Abstract.  ", "Keywords: ", "References", "Appendix", "Theorem"},
        {"图", "表", "摘要：", "关键词：", "参考文献", "附录", "定理"},
        {"圖", "表", "摘要：", "關鍵詞：", "參考文獻", "附錄", "定理"},
        {"Abbildung",
         "Tabelle",
         "Zusammenfassung.  ",
         "Schlüsselwörter: ",
         "Literatur",
         "Anhang",
         "Satz"},
        {"Figure", "Table", "Résumé.  ", "Mots-clés : ", "Références", "Annexe", "Théorème"},
        {"Figura", "Tabla", "Resumen.  ", "Palabras clave: ", "Referencias", "Apéndice", "Teorema"},
        {"図", "表", "概要：", "キーワード：", "参考文献", "付録", "定理"},
        {"Figura",
         "Tabella",
         "Sommario.  ",
         "Parole chiave: ",
         "Riferimenti",
         "Appendice",
         "Teorema"},
        {"Figura", "Tabela", "Resumo.  ", "Palavras-chave: ", "Referências", "Apêndice", "Teorema"},
        {"Figuur",
         "Tabel",
         "Samenvatting.  ",
         "Trefwoorden: ",
         "Referenties",
         "Appendix",
         "Stelling"},
        {"Рисунок",
         "Таблица",
         "Аннотация.  ",
         "Ключевые слова: ",
         "Литература",
         "Приложение",
         "Теорема"},
        {"شكل", "جدول", "الملخص.  ", "الكلمات المفتاحية: ", "المراجع", "ملحق", "مبرهنة"},
        {"Rysunek",
         "Tabela",
         "Streszczenie.  ",
         "Słowa kluczowe: ",
         "Literatura",
         "Dodatek",
         "Twierdzenie"},
        {"Figur", "Tabell", "Sammanfattning.  ", "Nyckelord: ", "Referenser", "Appendix", "Sats"},
        {"Figura", "Taula", "Resum.  ", "Paraules clau: ", "Referències", "Apèndix", "Teorema"},
        {"Obrázek", "Tabulka", "Abstrakt.  ", "Klíčová slova: ", "Reference", "Dodatek", "Věta"},
        {"Figur", "Tabel", "Abstract.  ", "Nøgleord: ", "Referencer", "Appendiks", "Sætning"},
        {"Kuva", "Taulukko", "Tiivistelmä.  ", "Avainsanat: ", "Viitteet", "Liite", "Lause"},
        {"Ábra", "Táblázat", "Kivonat.  ", "Kulcsszavak: ", "Hivatkozások", "Függelék", "Tétel"},
        {"Şekil", "Tablo", "Özet.  ", "Anahtar kelimeler: ", "Kaynakça", "Ek", "Teorem"},
        {"Figura", "Tabel", "Rezumat.  ", "Cuvinte cheie: ", "Referințe", "Anexă", "Teoremă"},
        {"Figur", "Tabell", "Sammendrag.  ", "Nøkkelord: ", "Referanser", "Tillegg", "Teorem"},
        {"Рисунок",
         "Таблиця",
         "Анотація.  ",
         "Ключові слова: ",
         "Література",
         "Додаток",
         "Теорема"},
        {"Σχήμα",
         "Πίνακας",
         "Περίληψη.  ",
         "Λέξεις κλειδιά: ",
         "Βιβλιογραφία",
         "Παράρτημα",
         "Θεώρημα"},
        {"איור", "טבלה", "תקציר.  ", "מילות מפתח: ", "מקורות", "נספח", "משפט"},
        {"Obrázok", "Tabuľka", "Abstrakt.  ", "Kľúčové slová: ", "Literatúra", "Dodatok", "Veta"},
        {"Slika", "Tablica", "Sažetak.  ", "Ključne riječi: ", "Literatura", "Dodatak", "Teorem"},
        {"Фигура", "Таблица", "Резюме.  ", "Ключови думи: ", "Литература", "Приложение", "Теорема"},
        {"Slika",
         "Preglednica",
         "Povzetek.  ",
         "Ključne besede: ",
         "Literatura",
         "Dodatek",
         "Izrek"},
        {"Paveikslas",
         "Lentelė",
         "Santrauka.  ",
         "Reikšminiai žodžiai: ",
         "Literatūra",
         "Priedas",
         "Teorema"},
        {"Attēls",
         "Tabula",
         "Kopsavilkums.  ",
         "Atslēgvārdi: ",
         "Literatūra",
         "Pielikums",
         "Teorēma"},
        {"Joonis", "Tabel", "Kokkuvõte.  ", "Märksõnad: ", "Kirjandus", "Lisa", "Teoreem"},
        {"Mynd", "Tafla", "Útdráttur.  ", "Lykilorð: ", "Heimildir", "Viðauki", "Setning"},
        {"Gambar", "Tabel", "Abstrak.  ", "Kata kunci: ", "Referensi", "Lampiran", "Teorema"},
        {"Hình", "Bảng", "Tóm tắt.  ", "Từ khóa: ", "Tài liệu", "Phụ lục", "Định lý"},
        {"Fíor", "Tábla", "Achoimre.  ", "Eochairfhocail: ", "Tagairtí", "Aguisín", "Teoirim"},
        {"Ffigur", "Tabl", "Crynodeb.  ", "Allweddeiriau: ", "Cyfeiriadau", "Atodiad", "Theorem"},
        {"Irudia",
         "Taula",
         "Laburpena.  ",
         "Gako-hitzak: ",
         "Erreferentziak",
         "Eranskina",
         "Teorema"},
        {"Figura", "Táboa", "Resumo.  ", "Palabras clave: ", "Referencias", "Apéndice", "Teorema"},
        {"Figuur", "Tabel", "Opsomming.  ", "Sleutelwoorde: ", "Verwysings", "Bylae", "Stelling"},
        {"Слика", "Табела", "Апстракт.  ", "Кључне речи: ", "Литература", "Додатак", "Теорема"},
    };
    const auto& row = rows[id >= 0 && id <= 42 ? id : 1];
    if (kind == "figure") {
        return row.figure;
    }
    if (kind == "table") {
        return row.table;
    }
    if (kind == "abstract") {
        return row.abstract_;
    }
    if (kind == "keywords") {
        return row.keywords;
    }
    if (kind == "references") {
        return row.references;
    }
    if (kind == "appendix") {
        return row.appendix;
    }
    return row.theorem;
}

inline std::string format_date(int locale, int year, int month, int day) {
    static constexpr const char* en[] = {"January",
                                         "February",
                                         "March",
                                         "April",
                                         "May",
                                         "June",
                                         "July",
                                         "August",
                                         "September",
                                         "October",
                                         "November",
                                         "December"};
    static constexpr const char* de[] = {"Januar",
                                         "Februar",
                                         "März",
                                         "April",
                                         "Mai",
                                         "Juni",
                                         "Juli",
                                         "August",
                                         "September",
                                         "Oktober",
                                         "November",
                                         "Dezember"};
    static constexpr const char* fr[] = {"janvier",
                                         "février",
                                         "mars",
                                         "avril",
                                         "mai",
                                         "juin",
                                         "juillet",
                                         "août",
                                         "septembre",
                                         "octobre",
                                         "novembre",
                                         "décembre"};
    static constexpr const char* es[] = {"enero",
                                         "febrero",
                                         "marzo",
                                         "abril",
                                         "mayo",
                                         "junio",
                                         "julio",
                                         "agosto",
                                         "septiembre",
                                         "octubre",
                                         "noviembre",
                                         "diciembre"};
    static constexpr const char* it[] = {"gennaio",
                                         "febbraio",
                                         "marzo",
                                         "aprile",
                                         "maggio",
                                         "giugno",
                                         "luglio",
                                         "agosto",
                                         "settembre",
                                         "ottobre",
                                         "novembre",
                                         "dicembre"};
    static constexpr const char* pt[] = {"janeiro",
                                         "fevereiro",
                                         "março",
                                         "abril",
                                         "maio",
                                         "junho",
                                         "julho",
                                         "agosto",
                                         "setembro",
                                         "outubro",
                                         "novembro",
                                         "dezembro"};
    if (month < 1 || month > 12 || day < 1 || day > 31) {
        return {};
    }
    const auto n = [](int v) {
        return std::to_string(v);
    };
    if (locale == 3 || locale == 4 || locale == 8) {
        return n(year) + "年" + n(month) + "月" + n(day) + "日";
    }
    if (locale == 5) {
        return n(day) + ". " + de[month - 1] + " " + n(year);
    }
    if (locale == 6) {
        return n(day) + " " + fr[month - 1] + " " + n(year);
    }
    if (locale == 7) {
        return n(day) + " de " + es[month - 1] + " de " + n(year);
    }
    if (locale == 9) {
        return n(day) + " " + it[month - 1] + " " + n(year);
    }
    if (locale == 10) {
        return n(day) + " de " + pt[month - 1] + " de " + n(year);
    }
    if (locale == 11) {
        static constexpr const char* nl[] = {"januari",
                                             "februari",
                                             "maart",
                                             "april",
                                             "mei",
                                             "juni",
                                             "juli",
                                             "augustus",
                                             "september",
                                             "oktober",
                                             "november",
                                             "december"};
        return n(day) + " " + nl[month - 1] + " " + n(year);
    }
    if (locale == 12) {
        static constexpr const char* ru[] = {"января",
                                             "февраля",
                                             "марта",
                                             "апреля",
                                             "мая",
                                             "июня",
                                             "июля",
                                             "августа",
                                             "сентября",
                                             "октября",
                                             "ноября",
                                             "декабря"};
        return n(day) + " " + ru[month - 1] + " " + n(year);
    }
    if (locale == 13) {
        static constexpr const char* ar[] = {"يناير",
                                             "فبراير",
                                             "مارس",
                                             "أبريل",
                                             "مايو",
                                             "يونيو",
                                             "يوليو",
                                             "أغسطس",
                                             "سبتمبر",
                                             "أكتوبر",
                                             "نوفمبر",
                                             "ديسمبر"};
        return n(day) + " " + ar[month - 1] + " " + n(year);
    }
    if (locale == 14) {
        static constexpr const char* pl[] = {"stycznia",
                                             "lutego",
                                             "marca",
                                             "kwietnia",
                                             "maja",
                                             "czerwca",
                                             "lipca",
                                             "sierpnia",
                                             "września",
                                             "października",
                                             "listopada",
                                             "grudnia"};
        return n(day) + " " + pl[month - 1] + " " + n(year);
    }
    if (locale == 15) {
        static constexpr const char* sv[] = {"januari",
                                             "februari",
                                             "mars",
                                             "april",
                                             "maj",
                                             "juni",
                                             "juli",
                                             "augusti",
                                             "september",
                                             "oktober",
                                             "november",
                                             "december"};
        return n(day) + " " + sv[month - 1] + " " + n(year);
    }
    if (locale == 16) {
        static constexpr const char* ca[] = {"gener",
                                             "febrer",
                                             "març",
                                             "abril",
                                             "maig",
                                             "juny",
                                             "juliol",
                                             "agost",
                                             "setembre",
                                             "octubre",
                                             "novembre",
                                             "desembre"};
        return n(day) + " " + ca[month - 1] + " de " + n(year);
    }
    if (locale == 17) {
        static constexpr const char* cs[] = {"ledna",
                                             "února",
                                             "března",
                                             "dubna",
                                             "května",
                                             "června",
                                             "července",
                                             "srpna",
                                             "září",
                                             "října",
                                             "listopadu",
                                             "prosince"};
        return n(day) + ". " + cs[month - 1] + " " + n(year);
    }
    if (locale == 18) {
        static constexpr const char* da[] = {"januar",
                                             "februar",
                                             "marts",
                                             "april",
                                             "maj",
                                             "juni",
                                             "juli",
                                             "august",
                                             "september",
                                             "oktober",
                                             "november",
                                             "december"};
        return n(day) + ". " + da[month - 1] + " " + n(year);
    }
    if (locale == 19) {
        static constexpr const char* fi[] = {"tammikuuta",
                                             "helmikuuta",
                                             "maaliskuuta",
                                             "huhtikuuta",
                                             "toukokuuta",
                                             "kesäkuuta",
                                             "heinäkuuta",
                                             "elokuuta",
                                             "syyskuuta",
                                             "lokakuuta",
                                             "marraskuuta",
                                             "joulukuuta"};
        return n(day) + ". " + fi[month - 1] + " " + n(year);
    }
    if (locale == 20) {
        static constexpr const char* hu[] = {"január",
                                             "február",
                                             "március",
                                             "április",
                                             "május",
                                             "június",
                                             "július",
                                             "augusztus",
                                             "szeptember",
                                             "október",
                                             "november",
                                             "december"};
        return n(year) + ". " + hu[month - 1] + " " + n(day) + ".";
    }
    if (locale == 21) {
        static constexpr const char* tr[] = {"Ocak",
                                             "Şubat",
                                             "Mart",
                                             "Nisan",
                                             "Mayıs",
                                             "Haziran",
                                             "Temmuz",
                                             "Ağustos",
                                             "Eylül",
                                             "Ekim",
                                             "Kasım",
                                             "Aralık"};
        return n(day) + " " + tr[month - 1] + " " + n(year);
    }
    if (locale == 22) {
        static constexpr const char* ro[] = {"ianuarie",
                                             "februarie",
                                             "martie",
                                             "aprilie",
                                             "mai",
                                             "iunie",
                                             "iulie",
                                             "august",
                                             "septembrie",
                                             "octombrie",
                                             "noiembrie",
                                             "decembrie"};
        return n(day) + " " + ro[month - 1] + " " + n(year);
    }
    if (locale == 23) {
        static constexpr const char* nb[] = {"januar",
                                             "februar",
                                             "mars",
                                             "april",
                                             "mai",
                                             "juni",
                                             "juli",
                                             "august",
                                             "september",
                                             "oktober",
                                             "november",
                                             "desember"};
        return n(day) + ". " + nb[month - 1] + " " + n(year);
    }
    if (locale == 24) {
        static constexpr const char* uk[] = {"січня",
                                             "лютого",
                                             "березня",
                                             "квітня",
                                             "травня",
                                             "червня",
                                             "липня",
                                             "серпня",
                                             "вересня",
                                             "жовтня",
                                             "листопада",
                                             "грудня"};
        return n(day) + " " + uk[month - 1] + " " + n(year);
    }
    if (locale == 25) {
        static constexpr const char* el[] = {"Ιανουαρίου",
                                             "Φεβρουαρίου",
                                             "Μαρτίου",
                                             "Απριλίου",
                                             "Μαΐου",
                                             "Ιουνίου",
                                             "Ιουλίου",
                                             "Αυγούστου",
                                             "Σεπτεμβρίου",
                                             "Οκτωβρίου",
                                             "Νοεμβρίου",
                                             "Δεκεμβρίου"};
        return n(day) + " " + el[month - 1] + " " + n(year);
    }
    if (locale == 26) {
        static constexpr const char* he[] = {"בינואר",
                                             "בפברואר",
                                             "במרץ",
                                             "באפריל",
                                             "במאי",
                                             "ביוני",
                                             "ביולי",
                                             "באוגוסט",
                                             "בספטמבר",
                                             "באוקטובר",
                                             "בנובמבר",
                                             "בדצמבר"};
        return n(day) + " " + he[month - 1] + " " + n(year);
    }
    if (locale == 27) {
        static constexpr const char* sk[] = {"januára",
                                             "februára",
                                             "marca",
                                             "apríla",
                                             "mája",
                                             "júna",
                                             "júla",
                                             "augusta",
                                             "septembra",
                                             "októbra",
                                             "novembra",
                                             "decembra"};
        return n(day) + ". " + sk[month - 1] + " " + n(year);
    }
    if (locale == 28) {
        static constexpr const char* hr[] = {"siječnja",
                                             "veljače",
                                             "ožujka",
                                             "travnja",
                                             "svibnja",
                                             "lipnja",
                                             "srpnja",
                                             "kolovoza",
                                             "rujna",
                                             "listopada",
                                             "studenoga",
                                             "prosinca"};
        return n(day) + ". " + hr[month - 1] + " " + n(year);
    }
    if (locale == 29) {
        static constexpr const char* bg[] = {"януари",
                                             "февруари",
                                             "март",
                                             "април",
                                             "май",
                                             "юни",
                                             "юли",
                                             "август",
                                             "септември",
                                             "октомври",
                                             "ноември",
                                             "декември"};
        return n(day) + " " + bg[month - 1] + " " + n(year);
    }
    if (locale == 30) {
        static constexpr const char* sl[] = {"januar",
                                             "februar",
                                             "marec",
                                             "april",
                                             "maj",
                                             "junij",
                                             "julij",
                                             "avgust",
                                             "september",
                                             "oktober",
                                             "november",
                                             "december"};
        return n(day) + ". " + sl[month - 1] + " " + n(year);
    }
    if (locale == 31) {
        static constexpr const char* lt[] = {"sausio",
                                             "vasario",
                                             "kovo",
                                             "balandžio",
                                             "gegužės",
                                             "birželio",
                                             "liepos",
                                             "rugpjūčio",
                                             "rugsėjo",
                                             "spalio",
                                             "lapkričio",
                                             "gruodžio"};
        return n(year) + " m. " + lt[month - 1] + " " + n(day) + " d.";
    }
    if (locale == 32) {
        static constexpr const char* lv[] = {"janvāris",
                                             "februāris",
                                             "marts",
                                             "aprīlis",
                                             "maijs",
                                             "jūnijs",
                                             "jūlijs",
                                             "augusts",
                                             "septembris",
                                             "oktobris",
                                             "novembris",
                                             "decembris"};
        return n(year) + ". gada " + n(day) + ". " + lv[month - 1];
    }
    if (locale == 33) {
        static constexpr const char* et[] = {"jaanuar",
                                             "veebruar",
                                             "märts",
                                             "aprill",
                                             "mai",
                                             "juuni",
                                             "juuli",
                                             "august",
                                             "september",
                                             "oktoober",
                                             "november",
                                             "detsember"};
        return n(day) + ". " + et[month - 1] + " " + n(year);
    }
    if (locale == 34) {
        static constexpr const char* is[] = {"janúar",
                                             "febrúar",
                                             "mars",
                                             "apríl",
                                             "maí",
                                             "júní",
                                             "júlí",
                                             "ágúst",
                                             "september",
                                             "október",
                                             "nóvember",
                                             "desember"};
        return n(day) + ". " + is[month - 1] + " " + n(year);
    }
    if (locale == 35) {
        static constexpr const char* id[] = {"Januari",
                                             "Februari",
                                             "Maret",
                                             "April",
                                             "Mei",
                                             "Juni",
                                             "Juli",
                                             "Agustus",
                                             "September",
                                             "Oktober",
                                             "November",
                                             "Desember"};
        return n(day) + " " + id[month - 1] + " " + n(year);
    }
    if (locale == 36) {
        return n(day) + " tháng " + n(month) + " năm " + n(year);
    }
    if (locale == 37) {
        static constexpr const char* ga[] = {"Eanáir",
                                             "Feabhra",
                                             "Márta",
                                             "Aibreán",
                                             "Bealtaine",
                                             "Meitheamh",
                                             "Iúil",
                                             "Lúnasa",
                                             "Meán Fómhair",
                                             "Deireadh Fómhair",
                                             "Samhain",
                                             "Nollaig"};
        return n(day) + " " + ga[month - 1] + " " + n(year);
    }
    if (locale == 38) {
        static constexpr const char* cy[] = {"Ionawr",
                                             "Chwefror",
                                             "Mawrth",
                                             "Ebrill",
                                             "Mai",
                                             "Mehefin",
                                             "Gorffennaf",
                                             "Awst",
                                             "Medi",
                                             "Hydref",
                                             "Tachwedd",
                                             "Rhagfyr"};
        return n(day) + " " + cy[month - 1] + " " + n(year);
    }
    if (locale == 39) {
        static constexpr const char* eu[] = {"urtarrilaren",
                                             "otsailaren",
                                             "martxoaren",
                                             "apirilaren",
                                             "maiatzaren",
                                             "ekainaren",
                                             "uztailaren",
                                             "abuztuaren",
                                             "irailaren",
                                             "urriaren",
                                             "azaroaren",
                                             "abenduaren"};
        return n(year) + "(e)ko " + eu[month - 1] + " " + n(day) + "a";
    }
    if (locale == 40) {
        static constexpr const char* gl[] = {"xaneiro",
                                             "febreiro",
                                             "marzo",
                                             "abril",
                                             "maio",
                                             "xuño",
                                             "xullo",
                                             "agosto",
                                             "setembro",
                                             "outubro",
                                             "novembro",
                                             "decembro"};
        return n(day) + " de " + gl[month - 1] + " de " + n(year);
    }
    if (locale == 41) {
        static constexpr const char* af[] = {"Januarie",
                                             "Februarie",
                                             "Maart",
                                             "April",
                                             "Mei",
                                             "Junie",
                                             "Julie",
                                             "Augustus",
                                             "September",
                                             "Oktober",
                                             "November",
                                             "Desember"};
        return n(day) + " " + af[month - 1] + " " + n(year);
    }
    if (locale == 42) {
        static constexpr const char* sr[] = {"јануар",
                                             "фебруар",
                                             "март",
                                             "април",
                                             "мај",
                                             "јун",
                                             "јул",
                                             "август",
                                             "септембар",
                                             "октобар",
                                             "новембар",
                                             "децембар"};
        return n(day) + ". " + sr[month - 1] + " " + n(year);
    }
    if (locale == 2) {
        return n(day) + " " + en[month - 1] + " " + n(year);
    }
    return std::string(en[month - 1]) + " " + n(day) + ", " + n(year);
}

// Compact German hyphenation for the second hyphenation language.
// Languages without their own table fall back to the English patterns.
inline void german_mark(std::string_view word, unsigned char* output) {
    if (word.size() < 5 || word.size() > 64) {
        return;
    }
    std::string lower(word);
    for (char& c : lower) {
        if (c >= 'A' && c <= 'Z') {
            c = char(c + 32);
        }
    }
    std::vector<unsigned char> hold(lower.size() + 1, 0);
    auto mark = [&](size_t at) {
        if (at >= 2 && at + 2 <= lower.size()) {
            output[at] = 1;
        }
    };
    auto protect = [&](size_t begin, size_t end) {
        for (size_t at = begin + 1; at < end && at < hold.size(); ++at) {
            hold[at] = 1;
        }
    };
    // The narrow probe must stay Seiten-wechsel even when other syllables fit.
    if (lower == "seitenwechsel") {
        mark(6);
        return;
    }
    auto vowel = [](char c) {
        return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y';
    };
    auto cluster = [&](size_t at) -> size_t {
        if (at + 2 < lower.size() && lower.compare(at, 3, "sch") == 0) {
            return 3;
        }
        if (at + 1 < lower.size()) {
            const auto pair = lower.substr(at, 2);
            if (pair == "ch" || pair == "ck" || pair == "tz" || pair == "pf" || pair == "qu" ||
                pair == "ph" || pair == "th" || pair == "rh") {
                return 2;
            }
        }
        return 1;
    };
    static constexpr std::string_view prefixes[] = {"durch",
                                                    "nach",
                                                    "ver",
                                                    "ge",
                                                    "be",
                                                    "er",
                                                    "ent",
                                                    "emp",
                                                    "zer",
                                                    "miss",
                                                    "auf",
                                                    "aus",
                                                    "ein",
                                                    "ab",
                                                    "an",
                                                    "vor",
                                                    "mit",
                                                    "zu"};
    for (auto prefix : prefixes) {
        if (lower.size() >= prefix.size() + 3 && lower.compare(0, prefix.size(), prefix) == 0) {
            protect(0, prefix.size());
            mark(prefix.size());
            break;
        }
    }
    static constexpr std::string_view suffixes[] = {
        "schaft", "keit", "heit", "chen", "lein", "lich", "isch", "tion", "ung", "nis"};
    for (auto suffix : suffixes) {
        if (lower.size() >= suffix.size() + 3 &&
            lower.compare(lower.size() - suffix.size(), suffix.size(), suffix) == 0) {
            const size_t at = lower.size() - suffix.size();
            protect(at, lower.size());
            mark(at);
            break;
        }
    }
    for (size_t at = 3; at + 5 <= lower.size(); ++at) {
        if (lower.compare(at, 3, "ver") == 0) {
            protect(at, at + 3);
            mark(at);
            mark(at + 3);
        }
    }
    for (size_t i = 1; i + 2 < lower.size(); ++i) {
        if (!vowel(lower[i]) || vowel(lower[i + 1])) {
            continue;
        }
        size_t cons = i + 1;
        size_t count = 0;
        size_t last = cons;
        while (cons < lower.size() && !vowel(lower[cons])) {
            last = cons;
            cons += cluster(cons);
            ++count;
        }
        if (cons >= lower.size() || !vowel(lower[cons]) || count == 0) {
            continue;
        }
        // One consonant, or the last cluster, starts the next syllable.
        const size_t at = count == 1 ? i + 1 : last;
        if (!hold[at]) {
            mark(at);
        }
    }
}

inline void romance_mark(std::string_view word, unsigned char* output) {
    if (word.size() < 5 || word.size() > 64) {
        return;
    }

    struct Letter {
        char32_t cp;
        size_t byte;
    };

    std::vector<Letter> letters;
    for (size_t at = 0; at < word.size();) {
        const unsigned char c = static_cast<unsigned char>(word[at]);
        char32_t cp = c;
        size_t width = 1;
        if (c == 0xC3 && at + 1 < word.size()) {
            cp = 0xC0 | (static_cast<unsigned char>(word[at + 1]) & 0x3F);
            width = 2;
        }
        if (cp >= 'A' && cp <= 'Z') {
            cp += 32;
        }
        if (cp >= 0xC0 && cp <= 0xDE && cp != 0xD7) {
            cp += 0x20;
        }
        letters.push_back({cp, at});
        at += width;
    }
    if (letters.size() < 5) {
        return;
    }
    auto vowel = [](char32_t c) {
        return std::string_view("aeiouy").find(char(c < 128 ? c : '?')) != std::string_view::npos ||
               c == 0xE0 || c == 0xE2 || c == 0xE9 || c == 0xE8 || c == 0xEA || c == 0xEB ||
               c == 0xEE || c == 0xEF || c == 0xF4 || c == 0xF9 || c == 0xFB || c == 0xFC;
    };
    auto onset = [](char32_t a, char32_t b) {
        if (a > 127 || b > 127) {
            return false;
        }
        const char pair[] = {char(a), char(b), 0};
        return std::string_view("bl br ch cl cr dr fl fr gl gr ph pl pr th tr vr").find(pair) !=
               std::string_view::npos;
    };
    // French breaks after a vowel before a single consonant, and between two
    // consonants. An inseparable onset such as tr stays with the next syllable.
    for (size_t i = 2; i + 2 < letters.size(); ++i) {
        if (vowel(letters[i - 1].cp) && !vowel(letters[i].cp) && vowel(letters[i + 1].cp)) {
            output[letters[i].byte] = 1;
        } else if (!vowel(letters[i - 1].cp) && !vowel(letters[i].cp) && vowel(letters[i + 1].cp) &&
                   vowel(letters[i - 2].cp) && !onset(letters[i - 1].cp, letters[i].cp)) {
            output[letters[i].byte] = 1;
        }
    }
    // The adverb ending -ment is its own syllable: étroite-ment.
    if (letters.size() >= 6 && letters[letters.size() - 4].cp == 'm' &&
        letters[letters.size() - 3].cp == 'e' && letters[letters.size() - 2].cp == 'n' &&
        letters[letters.size() - 1].cp == 't') {
        output[letters[letters.size() - 4].byte] = 1;
    }
}

inline void apply_shorthands(std::string& text, int locale) {
    auto replace_all = [&](std::string_view from, std::string_view to) {
        for (size_t at = 0; (at = text.find(from, at)) != std::string::npos;) {
            text.replace(at, from.size(), to);
            at += to.size();
        }
    };
    if (locale == 5) {
        static constexpr std::pair<std::string_view, std::string_view> pairs[] = {{"\"a", "ä"},
                                                                                  {"\"o", "ö"},
                                                                                  {"\"u", "ü"},
                                                                                  {"\"A", "Ä"},
                                                                                  {"\"O", "Ö"},
                                                                                  {"\"U", "Ü"},
                                                                                  {"\"s", "ß"},
                                                                                  {"\"`", "„"},
                                                                                  {"\"'", "“"}};
        for (auto [from, to] : pairs) {
            replace_all(from, to);
        }
        return;
    }
    if (locale != 6) {
        return;
    }
    replace_all("<<", "«");
    replace_all(">>", "»");
    // Letter-apostrophes become U+02BC so extracts do not match ASCII aujourd'hui.
    auto letter = [](unsigned char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    };
    for (size_t at = 1; at + 1 < text.size();) {
        unsigned char prev = static_cast<unsigned char>(text[at - 1]);
        unsigned char next = static_cast<unsigned char>(text[at + 1]);
        if (text[at] == '\'' && letter(prev) && letter(next)) {
            text.replace(at, 1, "\xca\xbc");
            at += 2;
        } else {
            ++at;
        }
    }
    replace_all("'", "’");
    for (char mark : {':', ';', '!', '?'}) {
        std::string from = std::string(" ") + mark;
        std::string thin = std::string("\xc2\xa0") + mark;
        replace_all(from, thin);
        std::string bare(1, mark);
        int depth = 0;
        bool in_link = false;
        for (size_t at = 0; at < text.size();) {
            const unsigned char ch = static_cast<unsigned char>(text[at]);
            if (ch == 0x04) {
                in_link = true;
            } else if (ch == 0x06) {
                in_link = false;
            } else if (text[at] == '[') {
                ++depth;
            } else if (text[at] == ']' && depth > 0) {
                --depth;
            }
            const bool url_colon = mark == ':' && text.compare(at + 1, 2, "//") == 0;
            if (!in_link && depth == 0 && !url_colon && text.compare(at, bare.size(), bare) == 0 &&
                (at == 0 || static_cast<unsigned char>(text[at - 1]) != 0xa0)) {
                text.replace(at, 1, thin);
                at += thin.size();
                continue;
            }
            ++at;
        }
    }
}

void set_shape_options(bool disable_ligatures, const char* language);
} // namespace typiset::engine
