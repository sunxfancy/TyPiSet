import {cite as citeNative, readCiteStyle} from 'typiset:native';

// Citation syntax belongs to this package: @cite-style, [@key] and [+@key].
export {readCiteStyle};

// The caller owns citation links and bibliography ordering. Numeric citations
// still use the article compiler's first-use numbering.
export function cite(records, style, key, narrative = false, locale = 'en') {
  const record = records.find(item => item.key === key);
  if (!record) throw Error('Undefined citation ' + key);
  return citeNative(record, style, key, narrative, locale);
}

export function expandInline(source, {citationStyle, bibliography, locale, render, check}) {
  return source.replace(/\[(\+?@)([\w:.-]+)\]/g, (all, sigil, id) => {
    const narrative = sigil === '+@';
    let value;
    if (citationStyle === 'author-year') {
      const record = bibliography.get(id);
      check(record, 'missing BibTeX record ' + id);
      value = '[@' + id + ']' + cite([record], citationStyle, id, narrative, locale);
    } else {
      check(!narrative, 'Narrative citations require @cite-style author-year');
      value = all;
    }
    return render(id, value, 'ref', '', 'bib:' + id);
  });
}
