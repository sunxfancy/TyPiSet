import {abbreviateName, catalogKey, hasCatalogLabel, joinList, label, pageWord, pluralize, resolveLocale, t} from './i18n.mjs';

// A group is an inline list of existing anchors, not a second counter system.

function compare(a, b) {
  for (let i = 0; i < Math.min(a.parts.length, b.parts.length); i++) {
    const delta = a.parts[i] - b.parts[i];
    if (delta) return delta;
  }
  return a.parts.length - b.parts.length;
}

function customName(name, names) {
  if (!name || !names) return null;
  return names.get(name) || names.get(name.toLowerCase()) || null;
}

function english(locale) {
  return !locale || locale === 'en' || locale === 'en-GB';
}

function displayName(name, locale, {abbr = false, names, sentence = false, customOnlyLower = false} = {}) {
  const key = catalogKey(locale, name);
  const custom = customName(name, names) || customName(key, names);
  // English @crefname/@crefabbr override catalog labels; other locales keep translations.
  const preferLocalized = !english(locale) && custom && hasCatalogLabel(key);
  let shown = custom?.name && !preferLocalized ? custom.name : label(locale, key).trimEnd();
  if (abbr) {
    shown = custom?.abbr && !preferLocalized ? custom.abbr
      : abbreviateName(label(locale, key), locale, key);
  }
  const shouldLower = !sentence && !abbr && shown && (
    !english(locale) ||
    (customOnlyLower && custom && english(locale))
  );
  if (shouldLower && shown && shown[0] === shown[0].toUpperCase() && shown[0] !== shown[0].toLowerCase())
    shown = shown[0].toLowerCase() + shown.slice(1);
  if (sentence) shown = capital(shown, locale);
  return shown;
}

function formatGroup(group, render, locale, options = {}) {
  const {name, items} = group;
  if (items.length === 1) {
    const raw = items[0].label;
    if (!name) return render(items[0].id, raw);
    const shown = displayName(name, locale, {...options, customOnlyLower: true});
    const custom = customName(name, options.names) || customName(catalogKey(locale, name), options.names);
    const text = shown + ' ' + (parseLabel(raw)?.[2] || raw.replace(name, '').trim());
    if (custom || !english(locale) || options.sentence)
      return render(items[0].id, options.sentence ? capital(text, locale) : text);
    return render(items[0].id, raw);
  }
  let shown = displayName(name, locale, options);
  if (options.sentence) shown = capital(shown, locale);
  items.sort(compare);
  const fragments = [];
  for (let i = 0; i < items.length;) {
    const start = items[i];
    let last = i;
    while (last + 1 < items.length && items[last + 1].prefix === start.prefix &&
           items[last + 1].ordinal === items[last].ordinal + 1) last++;
    const prefix = i === 0 ? (items.length > 1 ? pluralize(locale, shown) : shown) + ' ' : '';
    let fragment = prefix + render(start.id, start.number);
    // Each visible endpoint has its own target. Two numbers stay explicit.
    if (last - i >= 2) {
      fragment += '-' + render(items[last].id, items[last].number);
      i = last;
    } else if (last - i === 1 && options.pairRange) {
      fragment += '-' + render(items[last].id, items[last].number);
      i = last;
    }
    fragments.push(fragment);
    i++;
  }
  const joined = joinList(locale, fragments);
  // One phrase link covers the compressed range when the group is consecutive.
  if (items.length > 1 && fragments.length === 1 && options.phraseLink)
    return render(items[0].id, stripMarks(joined));
  return joined;
}

function stripMarks(text) {
  return String(text).replace(/\x04[^\x05]*\x05/g, '').replace(/\x06/g, '');
}

function capital(labelText, locale) {
  if (locale === 'zh-CN' || locale === 'zh-TW' || locale === 'ja' || !labelText) return labelText;
  return labelText[0].toUpperCase() + labelText.slice(1);
}

function parseLabel(labelText, literal) {
  if (literal) return null;
  return /^(.+?) (\d{1,9}(?:\.\d{1,9})*)$/.exec(labelText);
}

export function pageReference(id, labels, render, locale, {plural = false} = {}) {
  if (!labels.has(id)) throw Error('unknown anchor ' + id);
  const lang = resolveLocale(locale);
  const word = lang === 'zh-CN' || lang === 'zh-TW' ? '' : pageWord(locale, plural);
  const tail = lang === 'zh-CN' ? ' 页' : lang === 'zh-TW' ? ' 頁' : '';
  return render(id, word + '\u2039' + id + '\u203a' + tail);
}

export function namedReference(id, labels, titles, render, locale, {kinds} = {}) {
  if (!labels.has(id)) throw Error('unknown anchor ' + id);
  const title = titles?.get(id);
  if (title) return render(id, title);
  const name = labels.get(id);
  const kind = kinds?.get(id);
  const prefix = kind ? t(locale, kind) + ' ' : '';
  return render(id, prefix + name);
}

function localizedReference(id, labels, render, locale, names, {sentence = false, abbr = false, literalTitles} = {}) {
  if (!labels.has(id)) throw Error('unknown anchor ' + id);
  const labelText = labels.get(id);
  const match = parseLabel(labelText, literalTitles?.has(id));
  if (!match) return render(id, sentence ? capital(labelText, locale) : labelText);
  const custom = customName(match[1], names) || customName(catalogKey(locale, match[1]), names);
  let shown = displayName(match[1], locale, {abbr, names, sentence, customOnlyLower: true}) + ' ' + match[2];
  const kind = catalogKey(locale, match[1]);
  const lowerEnglish = new Set(['Theorem', 'Lemma', 'Corollary', 'Proposition', 'Assumption',
    'Definition', 'Example', 'Remark', 'Claim']);
  if (!custom && english(locale) && !abbr && !sentence && lowerEnglish.has(kind) &&
      shown[0] === shown[0].toUpperCase())
    shown = shown[0].toLowerCase() + shown.slice(1);
  return render(id, shown);
}

function algorithmStepLine(labelText) {
  return /, line (\d+)$/.exec(labelText)?.[1]
    || /, Zeile (\d+)$/.exec(labelText)?.[1]
    || /, ligne (\d+)$/.exec(labelText)?.[1]
    || / 第 (\d+) 行$/.exec(labelText)?.[1]
    || / 第(\d+)行$/.exec(labelText)?.[1];
}

export function expandInline(source, {labels, render, locale, literalTitles, titles, names, kinds}) {
  source = source.replace(/\bline \[#([\w:.-]+)\]/g, (all, id) => {
    if (!labels.has(id)) throw Error('unknown anchor ' + id);
    const line = algorithmStepLine(labels.get(id));
    return 'line ' + render(id, line || labels.get(id));
  });
  source = source.replace(
    /\[#([\w:.-]+)\s+page\]|\[#([\w:.-]+)\s+name\]|\[#([\w:.-]+)\s+abbr\]/g,
    (all, pageId, nameId, abbrId) => {
      if (pageId) return pageReference(pageId, labels, render, locale);
      if (nameId) return namedReference(nameId, labels, titles, render, locale, {kinds});
      return localizedReference(abbrId, labels, render, locale, names, {abbr: true, literalTitles});
    });
  source = source.replace(/\[#([\w:.-]+):#([\w:.-]+)\]/g, (all, from, to) =>
    explicitRange(from, to, labels, render, locale, literalTitles, names));
  return source.replace(
    /\[#{1,2}[\w:.-]+(?:\s*,\s*#[\w:.-]+)+\]|\[(#{1,2})([\w:.-]+)\]/g,
    (all, marks, id) => {
      const sentence = all.startsWith('[##');
      if (!id) {
        const text = smartRefs(all.replace('[##', '[#'), labels, render, locale, literalTitles, names, sentence);
        return sentence ? capital(text, locale) : text;
      }
      return localizedReference(id, labels, render, locale, names, {sentence, literalTitles});
    });
}

export function explicitRange(from, to, labels, render, locale, literalTitles, names) {
  if (!labels.has(from) || !labels.has(to)) throw Error('unknown anchor ' + from + ' or ' + to);
  const left = labels.get(from), right = labels.get(to);
  const a = parseLabel(left, literalTitles?.has(from));
  const b = parseLabel(right, literalTitles?.has(to));
  if (!a || !b || a[1] !== b[1]) {
    return joinList(locale, [render(from, left), render(to, right)]);
  }
  const shown = displayName(a[1], locale, {names, customOnlyLower: true});
  const plural = pluralize(locale, shown);
  return plural + ' ' + render(from, a[2]) + '-' + render(to, b[2]);
}

export function smartRefs(text, labels, render, locale='en', literalTitles, names, sentence = false) {
  if (!/^\[#[\w:.-]+(?:\s*,\s*#[\w:.-]+)+\]$/.test(text))
    throw Error('Invalid reference group ' + text);
  const ids = new Set(text.slice(2, -1).split(/\s*,\s*#/));
  const groups = new Map();
  for (const id of ids) {
    if (!labels.has(id)) throw Error('unknown anchor ' + id);
    const raw = labels.get(id);
    const match = parseLabel(raw, literalTitles?.has(id));
    if (!match) {
      // Unnumbered titles must remain independent, even when text repeats.
      groups.set(Symbol(), {items:[{id, label:raw}]});
      continue;
    }
    const [,name,number] = match;
    if (!groups.has(name)) groups.set(name, {name, items:[]});
    const parts = number.split('.').map(Number);
    const prefix = number.slice(0, number.lastIndexOf('.') + 1);
    groups.get(name).items.push({id,label:raw,number,parts,prefix,ordinal:parts.at(-1)});
  }
  return joinList(locale, Array.from(groups.values(), group =>
    formatGroup(group, render, locale, {names, sentence})));
}
