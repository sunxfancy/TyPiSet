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
  cited: 'cited on ',References:'References'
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
  and: ' et ', etAl: ' et al.', listAnd: ' et ', page: 'p. ', pages: 'p. ',
  cited: 'cité p. ', References: 'Références'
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

const catalogs = {en, 'en-GB': en, 'zh-CN': zh, 'zh-TW': zhTW, de, fr, es, ja};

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
    ja: 'ja', 'ja-jp': 'ja', japanese: 'ja'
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
    es: ['enero','febrero','marzo','abril','mayo','junio','julio','agosto','septiembre','octubre','noviembre','diciembre']
  };
  const month = Number(mo), day = Number(d);
  if (lang === 'zh-CN' || lang === 'zh-TW' || lang === 'ja') return y + '年' + month + '月' + day + '日';
  if (lang === 'de') return day + '. ' + months.de[month - 1] + ' ' + y;
  if (lang === 'fr') return day + ' ' + months.fr[month - 1] + ' ' + y;
  if (lang === 'es') return day + ' de ' + months.es[month - 1] + ' de ' + y;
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
