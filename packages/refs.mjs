import {joinList, pluralize} from './i18n.mjs';

// A group is an inline list of existing anchors, not a second counter system.

function compare(a, b) {
  for (let i = 0; i < Math.min(a.parts.length, b.parts.length); i++) {
    const delta = a.parts[i] - b.parts[i];
    if (delta) return delta;
  }
  return a.parts.length - b.parts.length;
}

function formatGroup(group, render, locale) {
  const {name, items} = group;
  if (items.length === 1) return render(items[0].id, items[0].label);
  items.sort(compare);
  const fragments = [];
  for (let i = 0; i < items.length;) {
    const start = items[i];
    let last = i;
    while (last + 1 < items.length && items[last + 1].prefix === start.prefix &&
           items[last + 1].ordinal === items[last].ordinal + 1) last++;
    const prefix = i === 0 ? pluralize(locale, name) + ' ' : '';
    let fragment = render(start.id, prefix + start.number);
    // Each visible endpoint has its own target. Two numbers stay explicit.
    if (last - i >= 2) {
      fragment += '-' + render(items[last].id, items[last].number);
      i = last;
    }
    fragments.push(fragment);
    i++;
  }
  return joinList(locale, fragments);
}

function capital(label, locale) {
  if (locale === 'zh-CN' || !label) return label;
  return label[0].toUpperCase() + label.slice(1);
}

export function expandInline(source, {labels, render, locale, literalTitles}) {
  return source.replace(
    /\[#{1,2}[\w:.-]+(?:\s*,\s*#[\w:.-]+)+\]|\[(#{1,2})([\w:.-]+)\]/g,
    (all, marks, id) => {
      const sentence = all.startsWith('[##');
      if (!id) {
        const text = smartRefs(all.replace('[##', '[#'), labels, render, locale, literalTitles);
        return sentence ? capital(text, locale) : text;
      }
      if (!labels.has(id)) throw Error('unknown anchor ' + id);
      const label = labels.get(id);
      return render(id, sentence || marks === '##' ? capital(label, locale) : label);
    });
}

export function smartRefs(text, labels, render, locale='en', literalTitles) {
  if (!/^\[#[\w:.-]+(?:\s*,\s*#[\w:.-]+)+\]$/.test(text))
    throw Error('Invalid reference group ' + text);
  const ids = new Set(text.slice(2, -1).split(/\s*,\s*#/));
  const groups = new Map();
  for (const id of ids) {
    if (!labels.has(id)) throw Error('unknown anchor ' + id);
    const label = labels.get(id);
    const match = /^(.+?) (\d{1,9}(?:\.\d{1,9})*)$/.exec(label);
    if (!match || literalTitles?.has(id)) {
      // Unnumbered titles must remain independent, even when text repeats.
      groups.set(Symbol(), {items:[{id, label}]});
      continue;
    }
    const [,name,number] = match;
    if (!groups.has(name)) groups.set(name, {name, items:[]});
    const parts = number.split('.').map(Number);
    const prefix = number.slice(0, number.lastIndexOf('.') + 1);
    groups.get(name).items.push({id,label,number,parts,prefix,ordinal:parts.at(-1)});
  }
  return joinList(locale, Array.from(groups.values(), group => formatGroup(group, render, locale)));
}
