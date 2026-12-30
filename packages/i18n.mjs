// Document strings for built-in and custom packages. Lookup falls back to English.
const en = {
  Theorem: 'Theorem', Lemma: 'Lemma', Corollary: 'Corollary', Proposition: 'Proposition',
  Assumption: 'Assumption', Definition: 'Definition', Example: 'Example', Remark: 'Remark',
  Proof: 'Proof', Algorithm: 'Algorithm', Table: 'Table', Figure: 'Figure', System: 'System',
  Chart: 'Chart', Plot: 'Plot', Measurement: 'Measurement', Conversion: 'Conversion',
  Reaction: 'Reaction', Flow: 'Flow', Listing: 'Listing', Schedule: 'Schedule',
  Timing: 'Timing', Sequence: 'Sequence', Circuit: 'Circuit', Sample: 'Sample',
  Input: 'Input: ', Output: 'Output: ', Equation: 'Equation ', Section: 'Section',
  Mean: 'Mean', SampleSD: 'Sample SD', Median: 'Median', Range: 'Range', to: ' to ',
  and: ' and ', etAl: ' et al.', listAnd: ', and ', page: 'page ', pages: 'pages ',
  cited: 'cited on ', References: 'References',
  sectionName: 'section', subsectionName: 'subsection'
};

const zh = {
  Theorem: '定理', Lemma: '引理', Corollary: '推论', Proposition: '命题',
  Assumption: '假设', Definition: '定义', Example: '例', Remark: '注',
  Proof: '证明', Algorithm: '算法', Table: '表', Figure: '图', System: '方程组',
  Chart: '图表', Plot: '函数图', Measurement: '测量', Conversion: '换算',
  Reaction: '反应式', Flow: '流程图', Listing: '代码清单', Schedule: '进度表',
  Timing: '时序图', Sequence: '序列图', Circuit: '电路图', Sample: '样本',
  Input: '输入：', Output: '输出：', Equation: '公式 ',
  Mean: '均值', SampleSD: '样本标准差', Median: '中位数', Range: '范围', to: ' 至 ',
  and: ' 和 ', etAl: ' 等', listAnd: '、', page: '第 ', pages: '第 ',
  cited: '参见第 ', References: '参考文献'
};

const zhTW = {
  ...zh, Theorem: '定理', Figure: '圖', Table: '表', Proof: '證明', Algorithm: '演算法'
};

const de = {
  Theorem: 'Satz', Lemma: 'Lemma', Corollary: 'Korollar', Proposition: 'Proposition',
  Assumption: 'Annahme', Definition: 'Definition', Example: 'Beispiel', Remark: 'Bemerkung',
  Proof: 'Beweis', Algorithm: 'Algorithmus', Table: 'Tabelle', Figure: 'Abbildung', System: 'System',
  Chart: 'Diagramm', Plot: 'Graph', Measurement: 'Messung', Conversion: 'Umrechnung',
  Reaction: 'Reaktion', Flow: 'Ablauf', Listing: 'Listing', Schedule: 'Plan',
  Timing: 'Zeitablauf', Sequence: 'Sequenz', Circuit: 'Schaltung', Sample: 'Stichprobe',
  Input: 'Eingabe: ', Output: 'Ausgabe: ', Equation: 'Gleichung ', Section: 'Abschnitt',
  Mean: 'Mittelwert', SampleSD: 'Stichproben-SA', Median: 'Median', Range: 'Spanne', to: ' bis ',
  and: ' und ', etAl: ' et al.', listAnd: ' und ', page: 'Seite ', pages: 'Seiten ',
  cited: 'zitiert auf S. ', References: 'Literatur'
};

const fr = {
  Theorem: 'Théorème', Lemma: 'Lemme', Corollary: 'Corollaire', Proposition: 'Proposition',
  Assumption: 'Hypothèse', Definition: 'Définition', Example: 'Exemple', Remark: 'Remarque',
  Proof: 'Preuve', Algorithm: 'Algorithme', Table: 'Table', Figure: 'Figure', System: 'Système',
  Chart: 'Graphique', Plot: 'Courbe', Measurement: 'Mesure', Conversion: 'Conversion',
  Reaction: 'Réaction', Flow: 'Flux', Listing: 'Listing', Schedule: 'Planning',
  Timing: 'Chronogramme', Sequence: 'Séquence', Circuit: 'Circuit', Sample: 'Échantillon',
  Input: 'Entrée : ', Output: 'Sortie : ', Equation: 'Équation ', Section: 'section',
  Mean: 'Moyenne', SampleSD: 'Écart-type', Median: 'Médiane', Range: 'Étendue', to: ' à ',
  and: ' et ', etAl: ' et al.', listAnd: ' et ', page: 'p. ', pages: 'pp. ',
  cited: 'cité p. ', References: 'Références',
  sectionName: 'section', subsectionName: 'sous-section'
};

const es = {
  Theorem: 'Teorema', Lemma: 'Lema', Corollary: 'Corolario', Proposition: 'Proposición',
  Assumption: 'Supuesto', Definition: 'Definición', Example: 'Ejemplo', Remark: 'Observación',
  Proof: 'Demostración', Algorithm: 'Algoritmo', Table: 'Tabla', Figure: 'Figura', System: 'Sistema',
  Chart: 'Gráfico', Plot: 'Curva', Measurement: 'Medida', Conversion: 'Conversión',
  Reaction: 'Reacción', Flow: 'Flujo', Listing: 'Listado', Schedule: 'Plan',
  Timing: 'Tiempos', Sequence: 'Secuencia', Circuit: 'Circuito', Sample: 'Muestra',
  Input: 'Entrada: ', Output: 'Salida: ', Equation: 'Ecuación ',
  Mean: 'Media', SampleSD: 'DE muestral', Median: 'Mediana', Range: 'Rango', to: ' a ',
  and: ' y ', etAl: ' et al.', listAnd: ' y ', page: 'página ', pages: 'páginas ',
  cited: 'citado en la p. ', References: 'Referencias'
};

const ja = {
  Theorem: '定理', Lemma: '補題', Corollary: '系', Proposition: '命題',
  Assumption: '仮定', Definition: '定義', Example: '例', Remark: '注意',
  Proof: '証明', Algorithm: 'アルゴリズム', Table: '表', Figure: '図', System: '連立',
  Chart: '図表', Plot: 'グラフ', Measurement: '測定', Conversion: '換算',
  Reaction: '反応', Flow: '流れ', Listing: 'リスト', Schedule: '予定',
  Timing: 'タイミング', Sequence: 'シーケンス', Circuit: '回路', Sample: '標本',
  Input: '入力：', Output: '出力：', Equation: '式 ',
  Mean: '平均', SampleSD: '標本SD', Median: '中央値', Range: '範囲', to: ' から ',
  and: ' と ', etAl: ' ら', listAnd: '、', page: 'ページ ', pages: 'ページ ',
  cited: '参照 ', References: '参考文献'
};

const it = {
  ...en, Theorem: 'Teorema', Lemma: 'Lemma', Figure: 'Figura', Table: 'Tabella',
  References: 'Riferimenti', Proof: 'Dimostrazione'
};
const pt = {
  ...en, Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Figura', Table: 'Tabela',
  References: 'Referências', Proof: 'Demonstração'
};
const nl = {
  ...en, Theorem: 'Stelling', Lemma: 'Lemma', Figure: 'Figuur', Table: 'Tabel',
  References: 'Referenties', Proof: 'Bewijs'
};
const ru = {
  ...en, Theorem: 'Теорема', Lemma: 'Лемма', Figure: 'Рисунок', Table: 'Таблица',
  References: 'Литература', Proof: 'Доказательство'
};
const ar = {
  ...en, Theorem: 'مبرهنة', Lemma: 'توطئة', Figure: 'شكل', Table: 'جدول',
  References: 'المراجع', Proof: 'برهان'
};
const pl = {
  ...en, Theorem: 'Twierdzenie', Lemma: 'Lemat', Figure: 'Rysunek', Table: 'Tabela',
  References: 'Literatura', Proof: 'Dowód'
};
const sv = {
  ...en, Theorem: 'Sats', Lemma: 'Lemma', Figure: 'Figur', Table: 'Tabell',
  References: 'Referenser', Proof: 'Bevis'
};
const ca = {
  ...en, Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Figura', Table: 'Taula',
  References: 'Referències', Proof: 'Demostració'
};
const cs = {
  ...en, Theorem: 'Věta', Lemma: 'Lemma', Figure: 'Obrázek', Table: 'Tabulka',
  References: 'Reference', Proof: 'Důkaz'
};
const da = {
  ...en, Theorem: 'Sætning', Lemma: 'Lemma', Figure: 'Figur', Table: 'Tabel',
  References: 'Referencer', Proof: 'Bevis'
};
const fi = {
  ...en, Theorem: 'Lause', Lemma: 'Lemma', Figure: 'Kuva', Table: 'Taulukko',
  References: 'Viitteet', Proof: 'Todistus'
};
const hu = {
  ...en, Theorem: 'Tétel', Lemma: 'Lemma', Figure: 'Ábra', Table: 'Táblázat',
  References: 'Hivatkozások', Proof: 'Bizonyítás'
};
const tr = {
  ...en, Theorem: 'Teorem', Lemma: 'Lemma', Figure: 'Şekil', Table: 'Tablo',
  References: 'Kaynakça', Proof: 'İspat'
};
const ro = {
  ...en, Theorem: 'Teoremă', Lemma: 'Lemă', Figure: 'Figura', Table: 'Tabel',
  References: 'Referințe', Proof: 'Demonstrație'
};
const nb = {
  ...en, Theorem: 'Teorem', Lemma: 'Lemma', Figure: 'Figur', Table: 'Tabell',
  References: 'Referanser', Proof: 'Bevis'
};
const uk = {
  ...en, Theorem: 'Теорема', Lemma: 'Лема', Figure: 'Рисунок', Table: 'Таблиця',
  References: 'Література', Proof: 'Доведення'
};
const el = {
  ...en, Theorem: 'Θεώρημα', Lemma: 'Λήμμα', Figure: 'Σχήμα', Table: 'Πίνακας',
  References: 'Βιβλιογραφία', Proof: 'Απόδειξη'
};
const he = {
  ...en, Theorem: 'משפט', Lemma: 'למה', Figure: 'איור', Table: 'טבלה',
  References: 'מקורות', Proof: 'הוכחה'
};
const sk = {
  ...en, Theorem: 'Veta', Lemma: 'Lema', Figure: 'Obrázok', Table: 'Tabuľka',
  References: 'Literatúra', Proof: 'Dôkaz'
};
const hr = {
  ...en, Theorem: 'Teorem', Lemma: 'Lema', Figure: 'Slika', Table: 'Tablica',
  References: 'Literatura', Proof: 'Dokaz'
};
const bg = {
  ...en, Theorem: 'Теорема', Lemma: 'Лема', Figure: 'Фигура', Table: 'Таблица',
  References: 'Литература', Proof: 'Доказателство'
};
const sl = {
  ...en, Theorem: 'Izrek', Lemma: 'Lema', Figure: 'Slika', Table: 'Preglednica',
  References: 'Literatura', Proof: 'Dokaz'
};
const lt = {
  ...en, Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Paveikslas', Table: 'Lentelė',
  References: 'Literatūra', Proof: 'Įrodymas'
};
const lv = {
  ...en, Theorem: 'Teorēma', Lemma: 'Lemma', Figure: 'Attēls', Table: 'Tabula',
  References: 'Literatūra', Proof: 'Pierādījums'
};
const et = {
  ...en, Theorem: 'Teoreem', Lemma: 'Lemma', Figure: 'Joonis', Table: 'Tabel',
  References: 'Kirjandus', Proof: 'Tõestus'
};
const is = {
  ...en, Theorem: 'Setning', Lemma: 'Lemma', Figure: 'Mynd', Table: 'Tafla',
  References: 'Heimildir', Proof: 'Sönnun'
};
const id = {
  ...en, Theorem: 'Teorema', Lemma: 'Lemma', Figure: 'Gambar', Table: 'Tabel',
  References: 'Referensi', Proof: 'Bukti'
};
const vi = {
  ...en, Theorem: 'Định lý', Lemma: 'Bổ đề', Figure: 'Hình', Table: 'Bảng',
  References: 'Tài liệu', Proof: 'Chứng minh'
};
const ga = {
  ...en, Theorem: 'Teoirim', Lemma: 'Lemma', Figure: 'Fíor', Table: 'Tábla',
  References: 'Tagairtí', Proof: 'Cruthúnas'
};
const cy = {
  ...en, Theorem: 'Theorem', Lemma: 'Lemma', Figure: 'Ffigur', Table: 'Tabl',
  References: 'Cyfeiriadau', Proof: 'Prawf'
};
const eu = {
  ...en, Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Irudia', Table: 'Taula',
  References: 'Erreferentziak', Proof: 'Frogapena'
};
const gl = {
  ...en, Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Figura', Table: 'Táboa',
  References: 'Referencias', Proof: 'Demostración'
};
const af = {
  ...en, Theorem: 'Stelling', Lemma: 'Lemma', Figure: 'Figuur', Table: 'Tabel',
  References: 'Verwysings', Proof: 'Bewys'
};
const sr = {
  ...en, Theorem: 'Теорема', Lemma: 'Лема', Figure: 'Слика', Table: 'Табела',
  References: 'Литература', Proof: 'Доказ'
};

const catalogs = {en, 'en-GB': en, 'zh-CN': zh, 'zh-TW': zhTW, de, fr, es, ja, it, pt, nl, ru, ar, pl, sv, ca, cs, da, fi, hu, tr, ro, nb, uk, el, he, sk, hr, bg, sl, lt, lv, et, is, id, vi, ga, cy, eu, gl, af, sr};

export function resolveLocale(locale) {
  const raw = String(locale || 'en').trim();
  const tag = raw.replaceAll('_', '-');
  const lower = tag.toLowerCase();
  const aliases = {
    en: 'en', 'en-us': 'en', english: 'en', american: 'en',
    'en-gb': 'en-GB', 'en-uk': 'en-GB', british: 'en-GB', ukenglish: 'en-GB',
    zh: 'zh-CN', 'zh-cn': 'zh-CN', 'zh-hans': 'zh-CN', chinese: 'zh-CN',
    'zh-tw': 'zh-TW', 'zh-hant': 'zh-TW',
    de: 'de', 'de-de': 'de', german: 'de', ngerman: 'de',
    fr: 'fr', 'fr-fr': 'fr', french: 'fr', francais: 'fr',
    es: 'es', 'es-es': 'es', spanish: 'es',
    ja: 'ja', 'ja-jp': 'ja', japanese: 'ja',
    it: 'it', 'it-it': 'it', italian: 'it',
    pt: 'pt', 'pt-br': 'pt', 'pt-pt': 'pt', portuguese: 'pt',
    nl: 'nl', 'nl-nl': 'nl', dutch: 'nl',
    ru: 'ru', 'ru-ru': 'ru', russian: 'ru',
    ar: 'ar', 'ar-sa': 'ar', arabic: 'ar',
    pl: 'pl', 'pl-pl': 'pl', polish: 'pl',
    sv: 'sv', 'sv-se': 'sv', swedish: 'sv',
    ca: 'ca', 'ca-es': 'ca', catalan: 'ca',
    cs: 'cs', 'cs-cz': 'cs', czech: 'cs',
    da: 'da', 'da-dk': 'da', danish: 'da',
    fi: 'fi', 'fi-fi': 'fi', finnish: 'fi',
    hu: 'hu', 'hu-hu': 'hu', hungarian: 'hu', magyar: 'hu',
    tr: 'tr', 'tr-tr': 'tr', turkish: 'tr',
    ro: 'ro', 'ro-ro': 'ro', romanian: 'ro',
    nb: 'nb', no: 'nb', 'nb-no': 'nb', norwegian: 'nb', norsk: 'nb',
    uk: 'uk', 'uk-ua': 'uk', ukrainian: 'uk',
    el: 'el', 'el-gr': 'el', greek: 'el',
    he: 'he', 'he-il': 'he', hebrew: 'he',
    sk: 'sk', 'sk-sk': 'sk', slovak: 'sk',
    hr: 'hr', 'hr-hr': 'hr', croatian: 'hr',
    bg: 'bg', 'bg-bg': 'bg', bulgarian: 'bg',
    sl: 'sl', 'sl-si': 'sl', slovenian: 'sl',
    lt: 'lt', 'lt-lt': 'lt', lithuanian: 'lt',
    lv: 'lv', 'lv-lv': 'lv', latvian: 'lv',
    et: 'et', 'et-ee': 'et', estonian: 'et',
    is: 'is', 'is-is': 'is', icelandic: 'is',
    id: 'id', 'id-id': 'id', indonesian: 'id',
    vi: 'vi', 'vi-vn': 'vi', vietnamese: 'vi',
    ga: 'ga', 'ga-ie': 'ga', irish: 'ga',
    cy: 'cy', 'cy-gb': 'cy', welsh: 'cy',
    eu: 'eu', 'eu-es': 'eu', basque: 'eu',
    gl: 'gl', 'gl-es': 'gl', galician: 'gl',
    af: 'af', 'af-za': 'af', afrikaans: 'af',
    sr: 'sr', 'sr-rs': 'sr', serbian: 'sr'
  };
  return aliases[lower] || (Object.hasOwn(catalogs, tag) ? tag : 'en');
}

export function t(locale, key) {
  const lang = resolveLocale(locale);
  const value = catalogs[lang][key] ?? catalogs.en[key];
  if (value === undefined) throw Error('Missing translation ' + key);
  return value;
}

export function label(locale, name) {
  return catalogs[resolveLocale(locale)][name] ?? name;
}

export function hasCatalogLabel(name) {
  if (!name) return false;
  if (Object.hasOwn(catalogs.en, name)) return true;
  for (const table of Object.values(catalogs)) {
    if (Object.hasOwn(table, name)) return true;
  }
  return false;
}

export function catalogKey(locale, name) {
  const lang = resolveLocale(locale);
  if (!name) return name;
  if (Object.hasOwn(catalogs.en, name) || Object.hasOwn(catalogs[lang], name)) return name;
  const trimmed = name.trim();
  for (const table of [catalogs[lang], catalogs.en]) {
    for (const [key, value] of Object.entries(table)) {
      if (value === name || value.trim() === trimmed) return key;
    }
  }
  return name;
}

export function heading(locale, reference, title) {
  if (!title) return reference;
  const lang = resolveLocale(locale);
  return lang === 'zh-CN' || lang === 'zh-TW' || lang === 'ja'
    ? reference + '  ' + title
    : reference + '. ' + title;
}

export function academicHeading(locale, reference, title, proof = false) {
  const lang = resolveLocale(locale);
  if (lang === 'zh-CN' || lang === 'zh-TW' || lang === 'ja')
    return reference + (title ? '（' + title + '）' : '') + (proof ? '：' : '');
  return reference + (title ? ' (' + title + ')' : '') + '.';
}

export function stepReference(locale, reference, step) {
  const lang = resolveLocale(locale);
  if (lang === 'zh-CN' || lang === 'zh-TW') return reference + ' 第 ' + step + ' 行';
  if (lang === 'ja') return reference + ' 第' + step + '行';
  if (lang === 'de') return reference + ', Zeile ' + step;
  if (lang === 'fr') return reference + ', ligne ' + step;
  return reference + ', line ' + step;
}

export function joinList(locale, items) {
  const lang = resolveLocale(locale);
  if (lang === 'zh-CN' || lang === 'zh-TW' || lang === 'ja') return items.join('、');
  if (items.length < 2) return items.join('');
  if (items.length === 2) return items.join(t(locale, 'and'));
  return items.slice(0, -1).join(', ') + t(locale, 'listAnd') + items.at(-1);
}

export function pluralize(locale, name) {
  const lang = resolveLocale(locale);
  if (lang === 'zh-CN' || lang === 'zh-TW' || lang === 'ja') return name;
  if (lang === 'fr') {
    if (/s$/i.test(name) || /x$/i.test(name)) return name;
    return name + 's';
  }
  if (lang === 'de') return name;
  if (/sis$/.test(name)) return name.slice(0, -2) + 'es';
  if (/[^aeiou]y$/i.test(name)) return name.slice(0, -1) + 'ies';
  return name + (/(s|x|z|ch|sh)$/i.test(name) ? 'es' : 's');
}

export function authorList(locale, names, {full = false} = {}) {
  if (!names.length) return '';
  if (full || names.length === 1) {
    if (names.length === 1) return names[0];
    return joinList(locale, names);
  }
  if (names.length === 2) return names[0] + t(locale, 'and') + names[1];
  return names[0] + t(locale, 'etAl');
}

export function formatDate(locale, iso) {
  const m = /^(\d{4})-(\d{2})-(\d{2})$/.exec(String(iso));
  if (!m) return String(iso);
  const [, y, mo, d] = m;
  const lang = resolveLocale(locale);
  const months = {
    en: ['January','February','March','April','May','June','July','August','September','October','November','December'],
    de: ['Januar','Februar','März','April','Mai','Juni','Juli','August','September','Oktober','November','Dezember'],
    fr: ['janvier','février','mars','avril','mai','juin','juillet','août','septembre','octobre','novembre','décembre'],
    es: ['enero','febrero','marzo','abril','mayo','junio','julio','agosto','septiembre','octubre','noviembre','diciembre'],
    it: ['gennaio','febbraio','marzo','aprile','maggio','giugno','luglio','agosto','settembre','ottobre','novembre','dicembre'],
    pt: ['janeiro','fevereiro','março','abril','maio','junho','julho','agosto','setembro','outubro','novembro','dezembro'],
    nl: ['januari','februari','maart','april','mei','juni','juli','augustus','september','oktober','november','december'],
    ru: ['января','февраля','марта','апреля','мая','июня','июля','августа','сентября','октября','ноября','декабря'],
    ar: ['يناير','فبراير','مارس','أبريل','مايو','يونيو','يوليو','أغسطس','سبتمبر','أكتوبر','نوفمبر','ديسمبر'],
    pl: ['stycznia','lutego','marca','kwietnia','maja','czerwca','lipca','sierpnia','września','października','listopada','grudnia'],
    sv: ['januari','februari','mars','april','maj','juni','juli','augusti','september','oktober','november','december'],
    ca: ['gener','febrer','març','abril','maig','juny','juliol','agost','setembre','octubre','novembre','desembre'],
    cs: ['ledna','února','března','dubna','května','června','července','srpna','září','října','listopadu','prosince'],
    da: ['januar','februar','marts','april','maj','juni','juli','august','september','oktober','november','december'],
    fi: ['tammikuuta','helmikuuta','maaliskuuta','huhtikuuta','toukokuuta','kesäkuuta','heinäkuuta','elokuuta','syyskuuta','lokakuuta','marraskuuta','joulukuuta'],
    hu: ['január','február','március','április','május','június','július','augusztus','szeptember','október','november','december'],
    tr: ['Ocak','Şubat','Mart','Nisan','Mayıs','Haziran','Temmuz','Ağustos','Eylül','Ekim','Kasım','Aralık'],
    ro: ['ianuarie','februarie','martie','aprilie','mai','iunie','iulie','august','septembrie','octombrie','noiembrie','decembrie'],
    nb: ['januar','februar','mars','april','mai','juni','juli','august','september','oktober','november','desember'],
    uk: ['січня','лютого','березня','квітня','травня','червня','липня','серпня','вересня','жовтня','листопада','грудня'],
    el: ['Ιανουαρίου','Φεβρουαρίου','Μαρτίου','Απριλίου','Μαΐου','Ιουνίου','Ιουλίου','Αυγούστου','Σεπτεμβρίου','Οκτωβρίου','Νοεμβρίου','Δεκεμβρίου'],
    he: ['בינואר','בפברואר','במרץ','באפריל','במאי','ביוני','ביולי','באוגוסט','בספטמבר','באוקטובר','בנובמבר','בדצמבר'],
    sk: ['januára','februára','marca','apríla','mája','júna','júla','augusta','septembra','októbra','novembra','decembra'],
    hr: ['siječnja','veljače','ožujka','travnja','svibnja','lipnja','srpnja','kolovoza','rujna','listopada','studenoga','prosinca'],
    bg: ['януари','февруари','март','април','май','юни','юли','август','септември','октомври','ноември','декември'],
    sl: ['januar','februar','marec','april','maj','junij','julij','avgust','september','oktober','november','december'],
    lt: ['sausio','vasario','kovo','balandžio','gegužės','birželio','liepos','rugpjūčio','rugsėjo','spalio','lapkričio','gruodžio'],
    lv: ['janvāris','februāris','marts','aprīlis','maijs','jūnijs','jūlijs','augusts','septembris','oktobris','novembris','decembris'],
    et: ['jaanuar','veebruar','märts','aprill','mai','juuni','juuli','august','september','oktoober','november','detsember'],
    is: ['janúar','febrúar','mars','apríl','maí','júní','júlí','ágúst','september','október','nóvember','desember'],
    id: ['Januari','Februari','Maret','April','Mei','Juni','Juli','Agustus','September','Oktober','November','Desember'],
    vi: ['tháng 1','tháng 2','tháng 3','tháng 4','tháng 5','tháng 6','tháng 7','tháng 8','tháng 9','tháng 10','tháng 11','tháng 12'],
    ga: ['Eanáir','Feabhra','Márta','Aibreán','Bealtaine','Meitheamh','Iúil','Lúnasa','Meán Fómhair','Deireadh Fómhair','Samhain','Nollaig'],
    cy: ['Ionawr','Chwefror','Mawrth','Ebrill','Mai','Mehefin','Gorffennaf','Awst','Medi','Hydref','Tachwedd','Rhagfyr'],
    eu: ['urtarrilaren','otsailaren','martxoaren','apirilaren','maiatzaren','ekainaren','uztailaren','abuztuaren','irailaren','urriaren','azaroaren','abenduaren'],
    gl: ['xaneiro','febreiro','marzo','abril','maio','xuño','xullo','agosto','setembro','outubro','novembro','decembro'],
    af: ['Januarie','Februarie','Maart','April','Mei','Junie','Julie','Augustus','September','Oktober','November','Desember'],
    sr: ['јануар','фебруар','март','април','мај','јун','јул','август','септембар','октобар','новембар','децембар']
  };
  const month = Number(mo), day = Number(d);
  if (lang === 'zh-CN' || lang === 'zh-TW' || lang === 'ja') return y + '年' + month + '月' + day + '日';
  if (lang === 'de') return day + '. ' + months.de[month - 1] + ' ' + y;
  if (lang === 'fr') return day + ' ' + months.fr[month - 1] + ' ' + y;
  if (lang === 'es') return day + ' de ' + months.es[month - 1] + ' de ' + y;
  if (lang === 'it') return day + ' ' + months.it[month - 1] + ' ' + y;
  if (lang === 'pt') return day + ' de ' + months.pt[month - 1] + ' de ' + y;
  if (lang === 'nl') return day + ' ' + months.nl[month - 1] + ' ' + y;
  if (lang === 'ru') return day + ' ' + months.ru[month - 1] + ' ' + y;
  if (lang === 'ar') return day + ' ' + months.ar[month - 1] + ' ' + y;
  if (lang === 'pl') return day + ' ' + months.pl[month - 1] + ' ' + y;
  if (lang === 'sv') return day + ' ' + months.sv[month - 1] + ' ' + y;
  if (lang === 'ca') return day + ' ' + months.ca[month - 1] + ' de ' + y;
  if (lang === 'cs') return day + '. ' + months.cs[month - 1] + ' ' + y;
  if (lang === 'da') return day + '. ' + months.da[month - 1] + ' ' + y;
  if (lang === 'fi') return day + '. ' + months.fi[month - 1] + ' ' + y;
  if (lang === 'hu') return y + '. ' + months.hu[month - 1] + ' ' + day + '.';
  if (lang === 'tr') return day + ' ' + months.tr[month - 1] + ' ' + y;
  if (lang === 'ro') return day + ' ' + months.ro[month - 1] + ' ' + y;
  if (lang === 'nb') return day + '. ' + months.nb[month - 1] + ' ' + y;
  if (lang === 'uk') return day + ' ' + months.uk[month - 1] + ' ' + y;
  if (lang === 'el') return day + ' ' + months.el[month - 1] + ' ' + y;
  if (lang === 'he') return day + ' ' + months.he[month - 1] + ' ' + y;
  if (lang === 'sk') return day + '. ' + months.sk[month - 1] + ' ' + y;
  if (lang === 'hr') return day + '. ' + months.hr[month - 1] + ' ' + y;
  if (lang === 'bg') return day + ' ' + months.bg[month - 1] + ' ' + y;
  if (lang === 'sl') return day + '. ' + months.sl[month - 1] + ' ' + y;
  if (lang === 'lt') return y + ' m. ' + months.lt[month - 1] + ' ' + day + ' d.';
  if (lang === 'lv') return y + '. gada ' + day + '. ' + months.lv[month - 1];
  if (lang === 'et') return day + '. ' + months.et[month - 1] + ' ' + y;
  if (lang === 'is') return day + '. ' + months.is[month - 1] + ' ' + y;
  if (lang === 'id') return day + ' ' + months.id[month - 1] + ' ' + y;
  if (lang === 'vi') return day + ' tháng ' + month + ' năm ' + y;
  if (lang === 'ga') return day + ' ' + months.ga[month - 1] + ' ' + y;
  if (lang === 'cy') return day + ' ' + months.cy[month - 1] + ' ' + y;
  if (lang === 'eu') return y + '(e)ko ' + months.eu[month - 1] + ' ' + day + 'a';
  if (lang === 'gl') return day + ' de ' + months.gl[month - 1] + ' de ' + y;
  if (lang === 'af') return day + ' ' + months.af[month - 1] + ' ' + y;
  if (lang === 'sr') return day + '. ' + months.sr[month - 1] + ' ' + y;
  if (lang === 'en-GB') return day + ' ' + months.en[month - 1] + ' ' + y;
  return months.en[month - 1] + ' ' + day + ', ' + y;
}

export function pageWord(locale, plural = false) {
  const lang = resolveLocale(locale);
  if (lang === 'zh-CN') return '页';
  if (lang === 'zh-TW') return '頁';
  return t(locale, plural ? 'pages' : 'page');
}

const abbreviations = {
  en: {Theorem:'Thm.', Lemma:'Lem.', Corollary:'Cor.', Proposition:'Prop.', Assumption:'Assum.',
       Definition:'Def.', Example:'Ex.', Remark:'Rem.', Proof:'Pf.', Algorithm:'Alg.', Table:'Tab.',
       Figure:'Fig.', Equation:'Eq.', Section:'Sec.', Chapter:'Chap.', Claim:'Cl.', Step:'Step'},
  fr: {Theorem:'théor.', Lemma:'lemme', Corollary:'cor.', Proposition:'prop.', Assumption:'hyp.',
       Definition:'déf.', Example:'ex.', Remark:'rem.', Proof:'dém.', Algorithm:'alg.', Table:'tab.',
       Figure:'fig.', Equation:'éq.', Section:'sect.', Chapter:'chap.', Claim:'aff.', Step:'étape'},
  de: {Theorem:'Satz', Lemma:'Lem.', Corollary:'Kor.', Proposition:'Prop.', Assumption:'Ann.',
       Definition:'Def.', Example:'Bsp.', Remark:'Bem.', Proof:'Bew.', Algorithm:'Alg.', Table:'Tab.',
       Figure:'Abb.', Equation:'Gl.', Section:'Abschn.', Chapter:'Kap.', Claim:'Beh.', Step:'Schritt'}
};

export function abbreviateName(name, locale = 'en', key = '') {
  if (!name) return name;
  const lang = resolveLocale(locale);
  const table = abbreviations[lang] || abbreviations.en;
  if (key && table[key]) return table[key];
  if (table[name]) return table[name];
  const words = name.trim().split(/\s+/);
  if (words.length === 1) {
    const word = words[0];
    if (word.length <= 4) return word;
    const clipped = word.replace(/[aeiouàâäéèêëïîôùûü]/gi, '');
    return (clipped.slice(0, 3) || word.slice(0, 3)) + '.';
  }
  return words.map(word => word[0]).join('') + '.';
}
