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
  and: ' and ', etAl: ' et al.', listAnd: ', and '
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
  and: ' 和 ', etAl: ' 等', listAnd: '、'
};

const catalogs = {en, 'zh-CN': zh};

export function resolveLocale(locale) {
  return locale === 'zh-CN' ? 'zh-CN' : 'en';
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
  if (items.length === 2) return items.join(' and ');
  return items.slice(0, -1).join(', ') + t(locale, 'listAnd') + items.at(-1);
}

export function pluralize(locale, name) {
  if (resolveLocale(locale) === 'zh-CN') return name;
  if (/sis$/.test(name)) return name.slice(0, -2) + 'es';
  if (/[^aeiou]y$/i.test(name)) return name.slice(0, -1) + 'ies';
  return name + (/(s|x|z|ch|sh)$/i.test(name) ? 'es' : 's');
}

export function authorList(locale, names) {
  if (!names.length) return '';
  if (names.length === 1) return names[0];
  if (names.length === 2) return names[0] + t(locale, 'and') + names[1];
  return names[0] + t(locale, 'etAl');
}
