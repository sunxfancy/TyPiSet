import {abbreviateName, catalogKey, joinList, label, pageWord, pluralize, t} from './i18n.mjs';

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

function displayName(name, locale, {abbr = false, names} = {}) {
  const key = catalogKey(locale, name);
  const custom = customName(name, names) || customName(key, names);
  let shown = custom?.name || label(locale, key);
  if (abbr) shown = custom?.abbr || abbreviateName(shown);
  return shown;
}

function formatGroup(group, render, locale, options = {}) {
  const {name, items} = group;
  if (items.length === 1) {
    const raw = items[0].label;
    if (!name) return render(items[0].id, raw);
    const key = catalogKey(locale, name);
    const custom = customName(name, options.names) || customName(key, options.names);
    const shown = custom ? displayName(name, locale, options) : null;
    return render(items[0].id, shown ? raw.replace(name, shown) : raw);
  }
  const key = catalogKey(locale, name);
  const custom = customName(name, options.names) || customName(key, options.names);
  const shown = custom ? displayName(name, locale, options) : label(locale, key);
  items.sort(compare);
  const fragments = [];
  for (let i = 0; i < items.length;) {
    const start = items[i];
    let last = i;
    while (last + 1 < items.length && items[last + 1].prefix === start.prefix &&
           items[last + 1].ordinal === items[last].ordinal + 1) last++;
    const prefix = i === 0 ? (items.length > 1 ? pluralize(locale, shown) : shown) + ' ' : '';
    let fragment = render(start.id, prefix + start.number);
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
  return joinList(locale, fragments);
}

function capital(labelText, locale) {
  if (locale === 'zh-CN' || !labelText) return labelText;
  return labelText[0].toUpperCase() + labelText.slice(1);
}

function parseLabel(labelText, literal) {
  if (literal) return null;
  return /^(.+?) (\d{1,9}(?:\.\d{1,9})*)$/.exec(labelText);
}

export function pageReference(id, labels, render, locale, {plural = false} = {}) {
  if (!labels.has(id)) throw Error('unknown anchor ' + id);
  const word = locale === 'zh-CN' ? '' : pageWord(locale, plural);
  const tail = locale === 'zh-CN' ? ' 页' : '';
  return render(id, word + '\u2039' + id + '\u203a' + tail);
}

export function namedReference(id, labels, titles, render) {
  if (!labels.has(id)) throw Error('unknown anchor ' + id);
  return render(id, titles?.get(id) || labels.get(id));
}

function algorithmStepLine(labelText) {
  return /, line (\d+)$/.exec(labelText)?.[1]
    || /, Zeile (\d+)$/.exec(labelText)?.[1]
    || /, ligne (\d+)$/.exec(labelText)?.[1]
    || / 第 (\d+) 行$/.exec(labelText)?.[1]
    || / 第(\d+)行$/.exec(labelText)?.[1];
}

export function expandInline(source, {labels, render, locale, literalTitles, titles, names}) {
  source = source.replace(/\bline \[#([\w:.-]+)\]/g, (all, id) => {
    if (!labels.has(id)) throw Error('unknown anchor ' + id);
    const line = algorithmStepLine(labels.get(id));
    return 'line ' + render(id, line || labels.get(id));
  });
  source = source.replace(
    /\[#([\w:.-]+)\s+page\]|\[#([\w:.-]+)\s+name\]|\[#([\w:.-]+)\s+abbr\]/g,
    (all, pageId, nameId, abbrId) => {
      if (pageId) return pageReference(pageId, labels, render, locale);
      if (nameId) return namedReference(nameId, labels, titles, render);
      if (!labels.has(abbrId)) throw Error('unknown anchor ' + abbrId);
      const text = labels.get(abbrId);
      const match = parseLabel(text, literalTitles?.has(abbrId));
      if (!match) return render(abbrId, text);
      return render(abbrId, displayName(match[1], locale, {abbr: true, names}) + ' ' + match[2]);
    });
  source = source.replace(/\[#([\w:.-]+):#([\w:.-]+)\]/g, (all, from, to) =>
    explicitRange(from, to, labels, render, locale, literalTitles, names));
  return source.replace(
    /\[#{1,2}[\w:.-]+(?:\s*,\s*#[\w:.-]+)+\]|\[(#{1,2})([\w:.-]+)\]/g,
    (all, marks, id) => {
      const sentence = all.startsWith('[##');
      if (!id) {
        const text = smartRefs(all.replace('[##', '[#'), labels, render, locale, literalTitles, names);
        return sentence ? capital(text, locale) : text;
      }
      if (!labels.has(id)) throw Error('unknown anchor ' + id);
      const labelText = labels.get(id);
      const match = parseLabel(labelText, literalTitles?.has(id));
      const key = match && catalogKey(locale, match[1]);
      const custom = match && (customName(match[1], names) || customName(key, names));
      const shown = custom
        ? displayName(match[1], locale, {names}) + ' ' + match[2]
        : labelText;
      return render(id, sentence || marks === '##' ? capital(shown, locale) : shown);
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
  const key = catalogKey(locale, a[1]);
  const custom = customName(a[1], names) || customName(key, names);
  const shown = custom ? displayName(a[1], locale, {names}) : label(locale, key);
  const plural = pluralize(locale, shown);
  return render(from, plural + ' ' + a[2]) + '-' + render(to, b[2]);
}

export function smartRefs(text, labels, render, locale='en', literalTitles, names) {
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
  return joinList(locale, Array.from(groups.values(), group => formatGroup(group, render, locale, {names})));
}
