import {authorList} from './i18n.mjs';

// Citation syntax belongs to this package: @cite-style, [@key] and [+@key].
export function readCiteStyle(args) {
  const style = args.trim();
  if (style !== 'numeric' && style !== 'author-year')
    throw Error('Expected numeric or author-year');
  return style;
}

// The caller owns citation links and bibliography ordering. Numeric citations
// still use the article compiler's first-use numbering.
export function cite(records, style, key, narrative = false, locale = 'en') {
  if (style !== 'author-year') throw Error('Unsupported citation style ' + style);
  const record = records.find(item => item.key === key);
  if (!record) throw Error('Undefined citation ' + key);
  if (!record.author || !record.year) throw Error('Missing author or year for ' + key);

  const names = record.familyNames || record.author.split(/\s+and\s+/i).map(name => {
    const parts = name.trim().split(',');
    return parts.length > 1 ? parts[0].trim() : parts[0].split(/\s+/).pop();
  });
  if (!names.length || names.some(name => !name)) throw Error('Missing family name for ' + key);

  const label = authorList(locale, names);
  return narrative ? label + ' (' + record.year + ')' :
    '(' + label + ', ' + record.year + ')';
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
