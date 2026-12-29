// Plain-text BibTeX reader. Braces protect case and corporate author names.
// No expansion of TeX commands, string macros, crossrefs or external files.
globalThis.__readBib = function readBib(source) {
  if (typeof source !== 'string') throw Error('Expected BibTeX text');
  const records = [], keys = new Set();
  let pos = source.charCodeAt(0) === 0xfeff ? 1 : 0;
  function fail(message) {
    throw Error('BibTeX line ' + source.slice(0, pos).split('\n').length + ': ' + message);
  }
  function spaces() {
    while (pos < source.length) {
      if (source[pos] === '%') {
        while (pos < source.length && source[pos] !== '\n') pos++;
      } else if (/\s/.test(source[pos])) pos++;
      else break;
    }
  }
  function take(ch) {
    spaces();
    if (source[pos] !== ch) return false;
    pos++;
    return true;
  }
  function expect(ch) {
    if (!take(ch)) fail('Expected ' + ch);
  }
  function token(pattern, what) {
    spaces();
    pattern.lastIndex = pos;
    const match = pattern.exec(source);
    if (!match) fail('Expected ' + what);
    pos = pattern.lastIndex;
    return match[0];
  }
  function value() {
    spaces();
    const open = source[pos];
    if (open !== '{' && open !== '"') return token(/\d+/y, 'braced, quoted or numeric field');
    const end = open === '{' ? '}' : '"';
    let depth = 0;
    const start = ++pos;
    while (pos < source.length) {
      const ch = source[pos++];
      if (ch === '\\') pos++;
      else if (depth === 0 && ch === end) return source.slice(start, pos - 1);
      else if (ch === '{') depth++;
      else if (ch === '}' && --depth < 0) fail('Unmatched closing brace');
    }
    fail('Unclosed field');
  }
  function plain(text) {
    const result = text.replace(/[{}]/g, '').replace(/\\([&%_#"])/g, '$1')
      .replace(/\s+/g, ' ').trim();
    if (/[^\x20-\x7e]/.test(result)) fail('Expected printable ASCII fields');
    return result;
  }
  function names(raw) {
    // Only top-level "and" separates authors. Keep {Research and Development} intact.
    const result = [];
    let from = 0, depth = 0;
    function add(end) {
      const person = raw.slice(from, end).trim();
      const name = plain(person);
      if (!name) fail('Empty author name');
      const family = person.startsWith('{') && person.endsWith('}') ? name :
        name.includes(',') ? name.split(',')[0].trim() : name.split(' ').pop();
      if (!family) fail('Missing family name');
      result.push(family);
    }
    for (let i = 0; i < raw.length; ++i) {
      if (raw[i] === '\\') ++i;
      else if (raw[i] === '{') depth++;
      else if (raw[i] === '}') depth--;
      else if (!depth && raw.slice(i, i+5).toLowerCase() === ' and ') {
        add(i);
        from = i + 5;
        i += 3;
      }
    }
    add(raw.length);
    return result;
  }
  function format(r) {
    const journal = [r.journal, r.volume && r.volume + (r.number ? '(' + r.number + ')' : '')]
      .filter(Boolean).join(' ');
    const venue = r.type === 'article' ? journal :
      r.type === 'book' ? r.publisher : r.booktitle;
    const details = [venue, r.pages && r.pages.replace(/--/g, '-')].filter(Boolean).join(', ');
    const title = r.title + (/[.!?]$/.test(r.title) ? '' : '.');
    return [r.author + ' (' + r.year + ').', title, details && details + '.',
            r.doi && 'DOI ' + r.doi].filter(Boolean).join(' ');
  }
  spaces();
  while (pos < source.length) {
    expect('@');
    const type = token(/[a-z]+/iy, 'entry type').toLowerCase();
    if (!['article', 'book', 'inproceedings'].includes(type)) fail('Unsupported type ' + type);
    const end = take('{') ? '}' : take('(') ? ')' : null;
    if (!end) fail('Expected { or (');
    const key = token(/[a-z0-9_.:-]+/iy, 'citation key');
    if (key.length > 92) fail('Citation key too long');
    if (keys.has(key)) fail('Duplicate citation key ' + key);
    keys.add(key);
    expect(',');
    const fields = Object.create(null);
    let authors = '';
    while (!take(end)) {
      const field = token(/[a-z][a-z0-9_-]*/iy, 'field name').toLowerCase();
      if (Object.hasOwn(fields, field)) fail('Duplicate field ' + field + ' in ' + key);
      expect('=');
      const raw = value();
      if (field === 'author') authors = raw.replace(/\s+/g, ' ').trim();
      fields[field] = plain(raw);
      if (!take(',')) {
        expect(end);
        break;
      }
    }
    for (const required of ['author', 'title', 'year'])
      if (!fields[required]) fail('Missing ' + required + ' in ' + key);
    if (!/^\d{4}$/.test(fields.year)) fail('Expected four-digit year in ' + key);
    const record = {...fields, type, key, familyNames:names(authors)};
    record.entry = format(record);
    records.push(record);
    spaces();
  }
  return records;
};
