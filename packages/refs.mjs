import {joinList} from './i18n.mjs';
import {groupRefs} from 'typiset:native';

// A group is an inline list of existing anchors, not a second counter system.

export function expandInline(source, {labels, render, locale, literalTitles}) {
  return source.replace(
    /\[#[\w:.-]+(?:\s*,\s*#[\w:.-]+)+\]|\[#([\w:.-]+)\]/g,
    (all, id) => {
      if (!id) return smartRefs(all, labels, render, locale, literalTitles);
      if (!labels.has(id)) throw Error('unknown anchor ' + id);
      return render(id, labels.get(id));
    });
}

export function smartRefs(text, labels, render, locale='en', literalTitles) {
  const table = labels instanceof Map ? Object.fromEntries(labels) : labels;
  const literal = literalTitles ? [...literalTitles] : [];
  const groups = groupRefs(text, table, locale, literal);
  return joinList(locale, groups.map(group => {
    if (group.length === 1 && !group[0].rangeId && group[0].shown === table[group[0].id])
      return render(group[0].id, group[0].shown);
    return joinList(locale, group.map(mark => {
      let fragment = render(mark.id, mark.shown);
      if (mark.rangeId) fragment += '-' + render(mark.rangeId, mark.rangeShown);
      return fragment;
    }));
  }));
}
