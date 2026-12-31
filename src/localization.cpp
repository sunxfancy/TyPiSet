#include <iterator>
#include "localization.hpp"
#include <utility>

namespace typiset::engine {
int locale_id(std::string_view tag) {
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

const char* locale_tag(int id) {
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

const char* caption_word(int id, std::string_view kind) {
    struct Row {
        const char* figure;
        const char* table;
        const char* abstract;
        const char* keywords;
        const char* references;
        const char* appendix;
        const char* theorem;
    };

    static constexpr Row kRows[] = {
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
    const auto& row = kRows[id >= 0 && id <= 42 ? id : 1];
    if (kind == "figure") {
        return row.figure;
    }
    if (kind == "table") {
        return row.table;
    }
    if (kind == "abstract") {
        return row.abstract;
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

namespace {
// Rows follow the serialized locale IDs. Numeric date formats need no month names.
constexpr const char* kMonths[][12] = {
    {}, // 0
    {"January",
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
     "December"}, // 1 en
    {"January",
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
     "December"}, // 2 en
    {},           // 3
    {},           // 4
    {"Januar",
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
     "Dezember"}, // 5 de
    {"janvier",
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
     "décembre"}, // 6 fr
    {"enero",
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
     "diciembre"}, // 7 es
    {},            // 8
    {"gennaio",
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
     "dicembre"}, // 9 it
    {"janeiro",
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
     "dezembro"}, // 10 pt
    {"januari",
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
     "december"}, // 11 nl
    {"января",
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
     "декабря"}, // 12 ru
    {"يناير",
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
     "ديسمبر"}, // 13 ar
    {"stycznia",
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
     "grudnia"}, // 14 pl
    {"januari",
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
     "december"}, // 15 sv
    {"gener",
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
     "desembre"}, // 16 ca
    {"ledna",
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
     "prosince"}, // 17 cs
    {"januar",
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
     "december"}, // 18 da
    {"tammikuuta",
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
     "joulukuuta"}, // 19 fi
    {"január",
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
     "december"}, // 20 hu
    {"Ocak",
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
     "Aralık"}, // 21 tr
    {"ianuarie",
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
     "decembrie"}, // 22 ro
    {"januar",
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
     "desember"}, // 23 nb
    {"січня",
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
     "грудня"}, // 24 uk
    {"Ιανουαρίου",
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
     "Δεκεμβρίου"}, // 25 el
    {"בינואר",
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
     "בדצמבר"}, // 26 he
    {"januára",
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
     "decembra"}, // 27 sk
    {"siječnja",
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
     "prosinca"}, // 28 hr
    {"януари",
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
     "декември"}, // 29 bg
    {"januar",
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
     "december"}, // 30 sl
    {"sausio",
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
     "gruodžio"}, // 31 lt
    {"janvāris",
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
     "decembris"}, // 32 lv
    {"jaanuar",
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
     "detsember"}, // 33 et
    {"janúar",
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
     "desember"}, // 34 is
    {"Januari",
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
     "Desember"}, // 35 id
    {},           // 36
    {"Eanáir",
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
     "Nollaig"}, // 37 ga
    {"Ionawr",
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
     "Rhagfyr"}, // 38 cy
    {"urtarrilaren",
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
     "abenduaren"}, // 39 eu
    {"xaneiro",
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
     "decembro"}, // 40 gl
    {"Januarie",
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
     "Desember"}, // 41 af
    {"јануар",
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
     "децембар"}, // 42 sr
};
} // namespace

std::string format_date(int locale, int year, int month, int day) {

    if (month < 1 || month > 12 || day < 1 || day > 31) {
        return {};
    }
    const auto n = [](int v) {
        return std::to_string(v);
    };
    if (locale < 1 || locale >= static_cast<int>(std::size(kMonths))) {
        locale = 1;
    }
    const auto* name = kMonths[locale][month - 1];
    switch (locale) {
    case 3:
    case 4:
    case 8:
        return n(year) + "年" + n(month) + "月" + n(day) + "日";
    case 5:
    case 17:
    case 18:
    case 19:
    case 23:
    case 27:
    case 28:
    case 30:
    case 33:
    case 34:
    case 42:
        return n(day) + ". " + name + " " + n(year);
    case 6:
    case 9:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 21:
    case 22:
    case 24:
    case 25:
    case 26:
    case 29:
    case 35:
    case 37:
    case 38:
    case 41:
    case 2:
        return n(day) + " " + name + " " + n(year);
    case 7:
    case 10:
    case 40:
        return n(day) + " de " + name + " de " + n(year);
    case 16:
        return n(day) + " " + name + " de " + n(year);
    case 20:
        return n(year) + ". " + name + " " + n(day) + ".";
    case 31:
        return n(year) + " m. " + name + " " + n(day) + " d.";
    case 32:
        return n(year) + ". gada " + n(day) + ". " + name;
    case 36:
        return n(day) + " tháng " + n(month) + " năm " + n(year);
    case 39:
        return n(year) + "(e)ko " + name + " " + n(day) + "a";
    default:
        return std::string(name) + " " + n(day) + ", " + n(year);
    }
}

void apply_shorthands(std::string& text, int locale) {
    auto replace_all = [&](std::string_view from, std::string_view to) {
        for (size_t at = 0; (at = text.find(from, at)) != std::string::npos;) {
            text.replace(at, from.size(), to);
            at += to.size();
        }
    };
    if (locale == 5) {
        static constexpr std::pair<std::string_view, std::string_view> kPairs[] = {{"\"a", "ä"},
                                                                                   {"\"o", "ö"},
                                                                                   {"\"u", "ü"},
                                                                                   {"\"A", "Ä"},
                                                                                   {"\"O", "Ö"},
                                                                                   {"\"U", "Ü"},
                                                                                   {"\"s", "ß"},
                                                                                   {"\"`", "„"},
                                                                                   {"\"'", "“"}};
        for (auto [from, to] : kPairs) {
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

} // namespace typiset::engine
