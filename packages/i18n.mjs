// Document strings for built-in and custom packages. Lookup falls back to English.
const en = {
  Theorem: 'Theorem', Lemma: 'Lemma', Corollary: 'Corollary', Proposition: 'Proposition',
  Assumption: 'Assumption', Definition: 'Definition', Example: 'Example', Remark: 'Remark',
  Proof: 'Proof', Algorithm: 'Algorithm', Table: 'Table', Figure: 'Figure', System: 'System',
  Chart: 'Chart', Plot: 'Plot', Measurement: 'Measurement', Conversion: 'Conversion',
  Reaction: 'Reaction', Flow: 'Flow', Listing: 'Listing', Schedule: 'Schedule',
  Timing: 'Timing', Sequence: 'Sequence', Circuit: 'Circuit', Sample: 'Sample',
  Input: 'Input: ', Output: 'Output: ', Equation: 'Equation ',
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

function pack(overrides) {
  return {...en, ...overrides};
}

const catalogs = {
  en,
  'zh-CN': zh,
  fr: pack({
    Theorem: 'Théorème', Lemma: 'Lemme', Corollary: 'Corollaire', Proposition: 'Proposition',
    Assumption: 'Hypothèse', Definition: 'Définition', Example: 'Exemple', Remark: 'Remarque',
    Proof: 'Démonstration', Algorithm: 'Algorithme', Table: 'Tableau', Figure: 'Figure',
    Equation: 'Équation ', and: ' et ', etAl: ' et al.', listAnd: ' et ', to: ' à ',
    page: 'page ', pages: 'pages ', cited: 'cité p. ', References: 'Références'
  }),
  de: pack({
    Theorem: 'Satz', Lemma: 'Lemma', Corollary: 'Korollar', Proposition: 'Proposition',
    Assumption: 'Annahme', Definition: 'Definition', Example: 'Beispiel', Remark: 'Bemerkung',
    Proof: 'Beweis', Algorithm: 'Algorithmus', Table: 'Tabelle', Figure: 'Abbildung',
    Equation: 'Gleichung ', and: ' und ', etAl: ' et al.', listAnd: ' und ', to: ' bis ',
    page: 'Seite ', pages: 'Seiten ', cited: 'zitiert auf S. ', References: 'Literatur'
  }),
  es: pack({
    Theorem: 'Teorema', Lemma: 'Lema', Corollary: 'Corolario', Proposition: 'Proposición',
    Assumption: 'Hipótesis', Definition: 'Definición', Example: 'Ejemplo', Remark: 'Observación',
    Proof: 'Demostración', Algorithm: 'Algoritmo', Table: 'Tabla', Figure: 'Figura',
    Equation: 'Ecuación ', and: ' y ', etAl: ' et al.', listAnd: ' y ', to: ' a ',
    page: 'página ', pages: 'páginas ', cited: 'citado en la p. ', References: 'Referencias'
  }),
  it: pack({
    Theorem: 'Teorema', Lemma: 'Lemma', Corollary: 'Corollario', Proposition: 'Proposizione',
    Assumption: 'Ipotesi', Definition: 'Definizione', Example: 'Esempio', Remark: 'Osservazione',
    Proof: 'Dimostrazione', Algorithm: 'Algoritmo', Table: 'Tabella', Figure: 'Figura',
    Equation: 'Equazione ', and: ' e ', etAl: ' et al.', listAnd: ' e ', to: ' a ',
    page: 'pagina ', pages: 'pagine ', cited: 'citato a p. ', References: 'Bibliografia'
  }),
  pt: pack({
    Theorem: 'Teorema', Lemma: 'Lema', Corollary: 'Corolário', Proposition: 'Proposição',
    Assumption: 'Hipótese', Definition: 'Definição', Example: 'Exemplo', Remark: 'Observação',
    Proof: 'Demonstração', Algorithm: 'Algoritmo', Table: 'Tabela', Figure: 'Figura',
    Equation: 'Equação ', and: ' e ', etAl: ' et al.', listAnd: ' e ', to: ' a ',
    page: 'página ', pages: 'páginas ', cited: 'citado na p. ', References: 'Referências'
  })
};

const locales = new Set(Object.keys(catalogs));

export function resolveLocale(locale) {
  return locales.has(locale) ? locale : 'en';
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
  return resolveLocale(locale) === 'zh-CN' ? reference + '  ' + title : reference + '. ' + title;
}

export function academicHeading(locale, reference, title, proof = false) {
  if (resolveLocale(locale) === 'zh-CN')
    return reference + (title ? '（' + title + '）' : '') + (proof ? '：' : '');
  return reference + (title ? ' (' + title + ')' : '') + '.';
}

export function stepReference(locale, reference, step) {
  return resolveLocale(locale) === 'zh-CN'
    ? reference + ' 第 ' + step + ' 行'
    : reference + ', line ' + step;
}

export function joinList(locale, items) {
  if (resolveLocale(locale) === 'zh-CN') return items.join('、');
  if (items.length < 2) return items.join('');
  if (items.length === 2) return items.join(t(locale, 'and'));
  return items.slice(0, -1).join(', ') + t(locale, 'listAnd') + items.at(-1);
}

export function pluralize(locale, name) {
  if (resolveLocale(locale) === 'zh-CN') return name;
  if (resolveLocale(locale) === 'fr') {
    if (/s$/i.test(name) || /x$/i.test(name)) return name;
    return name + 's';
  }
  if (resolveLocale(locale) === 'de') return name;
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

export function pageWord(locale, plural = false) {
  if (resolveLocale(locale) === 'zh-CN') return plural ? '页' : '页';
  return t(locale, plural ? 'pages' : 'page');
}

export function abbreviateName(name) {
  if (!name) return name;
  const words = name.trim().split(/\s+/);
  if (words.length === 1) {
    const word = words[0];
    if (word.length <= 4) return word;
    return word.replace(/[aeiou]/gi, '').slice(0, 4) || word.slice(0, 3);
  }
  return words.map(word => word[0]).join('');
}
