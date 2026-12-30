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
function familyNames(record, key) {
  const names = record.familyNames || record.author.split(/\s+and\s+/i).map(name => {
    const parts = name.trim().split(',');
    return parts.length > 1 ? parts[0].trim() : parts[0].split(/\s+/).pop();
  });
  if (!names.length || names.some(name => !name)) throw Error('Missing family name for ' + key);
  return names;
}

export function cite(records, style, key, narrative = false, locale = 'en', part = '') {
  const record = records.find(item => item.key === key);
  if (!record) throw Error('Undefined citation ' + key);
  if (part === 'author' || part === 'year') {
    if (!record.author || !record.year) throw Error('Missing author or year for ' + key);
    return part === 'year' ? '(' + record.year + ')' : authorList(locale, familyNames(record, key));
  }
  if (style !== 'author-year') throw Error('Unsupported citation style ' + style);
  if (!record.author || !record.year) throw Error('Missing author or year for ' + key);
  const label = authorList(locale, familyNames(record, key));
  return narrative ? label + ' (' + record.year + ')' :
    '(' + label + ', ' + record.year + ')';
}

export function expandInline(source, {citationStyle, bibliography, locale, render, check}) {
  return source.replace(/\[(\+?@)([\w:.-]+)(?:\s+(author|year))?\]/g, (all, sigil, id, part) => {
    const narrative = sigil === '+@';
    let value;
    if (part) {
      check(!narrative, 'Author and year citations do not use +@');
      const record = bibliography.get(id);
      check(record, 'missing BibTeX record ' + id);
      value = '[@' + id + ']' + cite([record], citationStyle, id, false, locale, part);
    } else if (citationStyle === 'author-year') {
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
