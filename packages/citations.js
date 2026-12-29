// The caller owns citation links and bibliography ordering. Numeric citations
// still use the article compiler's first-use numbering.
globalThis.__cite = function cite(records, style, key, narrative = false) {
  if (style !== 'author-year') throw Error('Unsupported citation style ' + style);
  const record = records.find(item => item.key === key);
  if (!record) throw Error('Undefined citation ' + key);
  if (!record.author || !record.year) throw Error('Missing author or year for ' + key);

  const names = record.familyNames || record.author.split(/\s+and\s+/i).map(name => {
    const parts = name.trim().split(',');
    return parts.length > 1 ? parts[0].trim() : parts[0].split(/\s+/).pop();
  });
  if (!names.length || names.some(name => !name)) throw Error('Missing family name for ' + key);

  const label = names.length === 1 ? names[0] :
    names.length === 2 ? names.join(' and ') : names[0] + ' et al.';
  return narrative ? label + ' (' + record.year + ')' :
    '(' + label + ', ' + record.year + ')';
};
