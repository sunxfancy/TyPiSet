import {localeOption, t} from './i18n.mjs';

export function heading(locale, reference, title) {
  return title ? localeOption(locale, 'heading')(reference, title) : reference;
}

export function academicHeading(locale, reference, title, proof = false) {
  return localeOption(locale, 'academicHeading')(reference, title, proof);
}

export function stepReference(locale, reference, step) {
  return localeOption(locale, 'stepReference')(reference, step);
}

export function joinList(locale, items) {
  const join = localeOption(locale, 'joinList');
  if (join) return join(items);
  if (items.length < 2) return items.join('');
  if (items.length === 2) return items.join(t(locale, 'and'));
  return items.slice(0, -1).join(', ') + t(locale, 'listAnd') + items.at(-1);
}

export function pluralize(locale, name) {
  return localeOption(locale, 'pluralize')(name);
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
  return localeOption(locale, 'formatDate')(y, Number(mo), Number(d));
}

export function pageWord(locale, plural = false) {
  return localeOption(locale, 'pageWord')?.(plural) ?? t(locale, plural ? 'pages' : 'page');
}

export function formatPageReference(locale, marker, plural) {
  const word = pageWord(locale, plural);
  return localeOption(locale, 'pageReference')?.(marker, word) ?? word + marker;
}

export function abbreviateName(name, locale = 'en', key = '') {
  if (!name) return name;
  const table = localeOption(locale, 'abbreviations');
  if (key && Object.hasOwn(table, key)) return table[key];
  if (Object.hasOwn(table, name)) return table[name];
  const words = name.trim().split(/\s+/);
  if (words.length === 1) {
    const word = words[0];
    if (word.length <= 4) return word;
    const clipped = word.replace(/[aeiouàâäéèêëïîôùûü]/gi, '');
    return (clipped.slice(0, 3) || word.slice(0, 3)) + '.';
  }
  return words.map(word => word[0]).join('') + '.';
}
