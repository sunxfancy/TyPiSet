import {packs} from './locales/index.mjs';
// Preserve the public package API for existing scripts.
export * from './format.mjs';

const catalogs = Object.create(null);
const options = Object.create(null);
const aliases = Object.create(null);
const registered = new Map();

export function registerLocales({locales, localeOptions = {}}) {
  if (!locales || Object.getPrototypeOf(locales) !== Object.prototype || !Object.keys(locales).length)
    throw TypeError('Expected a nonempty locales object');
  for (const [tag, messages] of Object.entries(locales))
    registerLocale(tag, messages, localeOptions[tag]);
}

export function isRegisteredLocale(locale) {
  return registered.has(locale.toLowerCase().replaceAll('_', '-'));
}

export function registerLocale(locale, messages, rules = {}) {
  const raw = typeof locale === 'string' ? locale.trim().replaceAll('_', '-') : '';
  if (raw.length > 32 || !/^[a-z]{2,3}(-[a-z0-9]{2,8})*$/i.test(raw))
    throw TypeError('Invalid locale tag: ' + raw);
  if (!messages || typeof messages !== 'object' || Object.getPrototypeOf(messages) !== Object.prototype)
    throw TypeError('Expected a translation object');
  const entries = Object.entries(messages);
  for (const [key, value] of entries) {
    if (!key.trim() || typeof value !== 'string')
      throw TypeError('Invalid translation for ' + key);
  }
  const lower = raw.toLowerCase();
  const tag = registered.get(lower) ?? raw.split('-').map((part, i) => {
    if (!i) return part.toLowerCase();
    if (part.length === 2) return part.toUpperCase();
    if (part.length === 4) return part[0].toUpperCase() + part.slice(1).toLowerCase();
    return part.toLowerCase();
  }).join('-');
  if (!rules || Object.getPrototypeOf(rules) !== Object.prototype)
    throw TypeError('Expected locale options for ' + tag);
  const names = rules.aliases ?? [];
  if (!Array.isArray(names) || names.some(name => typeof name !== 'string' || !name.trim()))
    throw TypeError('Invalid locale aliases for ' + tag);
  for (const [key, value] of Object.entries(rules)) {
    if (key === 'aliases') continue;
    if (key === 'abbreviations') {
      if (!value || Object.getPrototypeOf(value) !== Object.prototype ||
          Object.values(value).some(v => typeof v !== 'string'))
        throw TypeError('Invalid abbreviations for ' + tag);
    } else if (typeof value !== 'function') throw TypeError('Invalid locale rule ' + key);
  }
  for (const name of names) aliases[name.toLowerCase().replaceAll('_', '-')] = tag;
  options[tag] = {...options[tag], ...rules};
  catalogs[tag] = {...catalogs[tag], ...Object.fromEntries(entries)};
  registered.set(lower, tag);
  return tag;
}

export function findLocale(locale) {
  let tag = String(locale || '').trim().replaceAll('_', '-').toLowerCase();
  if (!/^[a-z]+(-[a-z0-9]{2,8})*$/.test(tag)) return;
  while (tag) {
    if (registered.has(tag)) return registered.get(tag);
    if (Object.hasOwn(aliases, tag)) return aliases[tag];
    const end = tag.lastIndexOf('-');
    if (end < 0) break;
    tag = tag.slice(0, end);
  }
}

export function resolveLocale(locale) {
  return findLocale(locale) ?? 'en';
}

function* tables(locale, source = catalogs) {
  let tag = resolveLocale(locale);
  const seen = new Set();
  while (tag !== 'en' && !seen.has(tag)) {
    seen.add(tag);
    yield source[tag];
    const end = tag.lastIndexOf('-');
    tag = end < 0 ? 'en' : resolveLocale(tag.slice(0, end));
  }
  yield source.en;
}

function lookup(locale, key) {
  for (const table of tables(locale))
    if (Object.hasOwn(table, key)) return table[key];
}

export function t(locale, key) {
  const value = lookup(locale, key);
  if (value === undefined) throw Error('Missing translation ' + key);
  return value;
}

export function label(locale, name) {
  return lookup(locale, name) ?? name;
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
  if (!name || lookup(locale, name) !== undefined) return name;
  const trimmed = name.trim();
  for (const table of tables(locale)) {
    for (const [key, value] of Object.entries(table)) {
      if (value === name || value.trim() === trimmed) return key;
    }
  }
  return name;
}

export function localeOption(locale, key) {
  for (const table of tables(locale, options))
    if (Object.hasOwn(table, key)) return table[key];
}

for (const pack of packs) registerLocales(pack);
