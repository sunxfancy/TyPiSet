// Plain-text BibTeX reader. Braces protect case and corporate author names.
// No expansion of TeX commands or external files.
export function readRef(args) {
  const match = /^(\S+)(?:[ \t]+(.+))?$/.exec(String(args).trim());
  if (!match || !match[2]) throw Error('expected @ref key text');
  const key = match[1], entry = match[2].trimEnd();
  return {key, entry, text: '@ref ' + key + ' ' + entry};
}

export function readBib(source) {
  if (typeof source !== 'string') throw Error('Expected BibTeX text');
  const thesisTypes = new Set(['phdthesis', 'mastersthesis', 'thesis']);
  const records = [], entries = new Map();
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
  const strings = new Map([
    'January', 'February', 'March', 'April', 'May', 'June',
    'July', 'August', 'September', 'October', 'November', 'December',
  ].map(month => [month.slice(0, 3).toLowerCase(), month]));
  let remaining = 16 * 1024 * 1024;
  function value() {
    const parts = [];
    do {
      const part = atom();
      remaining -= part.length;
      if (remaining < 0) fail('Expanded bibliography too large');
      if (parts.length >= 4096) fail('Too many concatenated values');
      parts.push(part);
    } while (take('#'));
    return parts.join('');
  }
  function atom() {
    spaces();
    const open = source[pos];
    if (open !== '{' && open !== '"') {
      if (/\d/.test(open)) return token(/\d+/y, 'number');
      const name = token(/[a-z_][a-z0-9_.:-]*/iy, 'string name').toLowerCase();
      if (!strings.has(name)) fail('Undefined string ' + name);
      return strings.get(name);
    }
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
    const result = text.replace(/\\url\s*\{([^{}]*)\}/g, '$1')
      .replace(/[{}]/g, '').replace(/\\([&%_#"])/g, '$1')
      .replace(/\s+/g, ' ').trim();
    if (/[\x00-\x1f\x7f-\x9f\u202a-\u202e\u2066-\u2069]/.test(result))
      fail('Unexpected control character in field');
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
      // Split only outside protected name parts. An entire braced name
      // is literal, including commas and the conjunction "and".
      function splitOutside(separator) {
        const parts=[''];
        let level=0;
        for(const ch of person) {
          if(ch==='{')++level;
          if(ch==='}')--level;
          if(ch===separator && !level)parts.push('');
          else parts[parts.length-1]+=ch;
        }
        return parts;
      }
      const fields=splitOutside(',');
      if(fields.length>3 || fields.some(field=>!plain(field)))fail('Invalid author name');
      let family, given='', suffix='';
      if(fields.length>1) {
        family=plain(fields[0]);
        given=plain(fields.at(-1));
        if(fields.length===3)suffix=plain(fields[1]);
      } else {
        const parts=splitOutside(' ');
        let split=parts.length-1;
        for(let i=0;i<split;++i) {
          const c=parts[i][0];
          if(c!==c.toUpperCase()) { split=i; break; }
        }
        family=plain(parts.slice(split).join(' '));
        given=plain(parts.slice(0,split).join(' '));
      }
      if(!family)fail('Missing family name');
      result.push({family,given,suffix});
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

  spaces();
  while (pos < source.length) {
    expect('@');
    const type = token(/[a-z]+/iy, 'entry type').toLowerCase();
    if (type !== 'string' && !thesisTypes.has(type) &&
        !['article', 'book', 'incollection', 'inproceedings', 'proceedings',
          'misc', 'software', 'dataset', 'online', 'techreport', 'unpublished'].includes(type)) fail('Unsupported type ' + type);
    const end = take('{') ? '}' : take('(') ? ')' : null;
    if (!end) fail('Expected { or (');
    if (type === 'string') {
      const name = token(/[a-z_][a-z0-9_.:-]*/iy, 'string name').toLowerCase();
      if (strings.has(name)) fail('Duplicate string ' + name);
      expect('=');
      const raw = value();
      strings.set(name, raw);
      take(',');
      expect(end);
      spaces();
      continue;
    }
    const key = token(/[a-z0-9_.:-]+/iy, 'citation key');
    if (key.length > 92) fail('Citation key too long');
    if (entries.has(key)) fail('Duplicate citation key ' + key);
    const location = pos;
    expect(',');
    const fields = Object.create(null);
    let authors = '', editors = '';
    while (!take(end)) {
      const field = token(/[a-z][a-z0-9_-]*/iy, 'field name').toLowerCase();
      if (Object.hasOwn(fields, field)) fail('Duplicate field ' + field + ' in ' + key);
      expect('=');
      const raw = value();
      if (field === 'author') authors = raw.replace(/\s+/g, ' ').trim();
      if (field === 'editor') editors = raw.replace(/\s+/g, ' ').trim();
      fields[field] = plain(raw);
      if (!take(',')) {
        expect(end);
        break;
      }
    }
    entries.set(key, {type, fields, authors, editors, location});
    spaces();
  }

  const yearFromDate = date => /^\d{4}(?:-\d{2}(?:-\d{2})?)?$/.test(date || '')
    ? date.slice(0, 4) : undefined;
  // Proceedings supply shared metadata only. Resolve after parsing so the
  // parent can follow its papers without reordering citations.
  for (const [key, entry] of entries) {
    const {type, fields} = entry;
    let {authors, editors} = entry;
    pos = entry.location;
    if (fields.crossref !== undefined) {
      const expected = type === 'incollection' ? 'book' : 'proceedings';
      if (type !== 'inproceedings' && type !== 'incollection') fail('Unexpected crossref in ' + key);
      const parent = entries.get(fields.crossref);
      if (parent?.type !== expected)
        fail('Expected ' + expected + ' ' + fields.crossref + ' for ' + key);
      const shared = parent.fields;
      const inherit = (field, value, cost = value?.length) => {
        if (fields[field] !== undefined || !value) return;
        remaining -= cost;
        if (remaining < 0) fail('Expanded bibliography too large');
        fields[field] = value;
      };
      inherit('booktitle', shared.booktitle || shared.title);
      if (type === 'incollection') {
        inherit('edition', shared.edition);
        if (fields.editor === undefined && shared.editor) {
          inherit('editor', shared.editor, parent.editors.length);
          editors = parent.editors;
        }
      }
      if (!fields.date) inherit('year', shared.year || yearFromDate(shared.date));
      for (const field of ['publisher', 'address', 'volume', 'number', 'series', 'month'])
        inherit(field, shared[field]);
    }
    if (type === 'proceedings') {
      if (!fields.title && !fields.booktitle) fail('Missing proceedings title in ' + key);
      if (fields.year && !/^\d{4}$/.test(fields.year)) fail('Expected four-digit year in ' + key);
      continue;
    }
    if (type === 'incollection' && !fields.booktitle) fail('Missing booktitle in ' + key);
    const editedBook = type === 'book' && !fields.author && !!fields.editor;
    if (editedBook) {
      fields.author = fields.editor;
      authors = editors;
    }
    if (!fields.author && fields.organization) {
      fields.author = fields.organization;
      authors = '{' + fields.organization + '}';
    }
    if (!fields.year && /^\d{4}(?:-\d{2}(?:-\d{2})?)?$/.test(fields.date || ''))
      fields.year = fields.date.slice(0, 4);
    for (const required of ['author', 'title', 'year'])
      if (!fields[required]) fail('Missing ' + required + ' in ' + key);
    if (!/^\d{4}$/.test(fields.year)) fail('Expected four-digit year in ' + key);
    if (thesisTypes.has(type)) {
      fields.school ||= fields.institution;
      if (!fields.school) fail('Missing school or institution in ' + key);
      fields.address ||= fields.location;
      fields.degree = fields.type;
    }
    const people=names(authors);
    const editorNames = type === 'incollection' && fields.editor ? names(editors) : [];
    const record = {...fields, type, key, people, editorNames, editedBook,
                    familyNames:people.map(p=>p.family)};
    records.push(record);
  }
  return records;
}

function authorText(r, chinese, mode) {
  if(!mode)return r.author;
  const names=r.people.map(({given,family,suffix})=>{
    if(mode===1 && given) {
      given=given.split(' ').map(word=>word.split('-').map(part=>{
        if(!part)return '';
        if(/^(?:[A-Z]\.)+$/.test(part))return part;
        const first=String.fromCodePoint(part.codePointAt(0));
        return first.toLowerCase()===first.toUpperCase() ? part : first+'.';
      }).join('-')).join(' ');
    }
    return (given ? given+' ' : '')+family+(suffix ? ', '+suffix : '');
  });
  if(chinese)return names.join('、');
  if(names.length<3)return names.join(' and ');
  return names.slice(0,-1).join(', ')+', and '+names.at(-1);
}

// Conference presets compose only fields supplied by the author. Keep the
// common tail (notes, DOI, repository and access date) outside these patterns.
function thesisLabel(r, chinese, style) {
  const labels = {
    phdthesis: ['Ph.D. thesis', 'Ph.D. dissertation', 'Ph.D. Dissertation', '博士学位论文'],
    mastersthesis: ["Master's thesis", "Master's thesis", "Master's Thesis", '硕士学位论文'],
    thesis: ['Thesis', 'Thesis', 'Thesis', '学位论文'],
  };
  const row = labels[r.type];
  if (!Array.isArray(row)) return '';
  return r.degree || row[chinese ? 3 : style];
}

function publication(r, author, style, sentence, degree, editor) {
  const join = parts => parts.filter(Boolean).join(', ');
  const pages = r.pages?.replace(/--/g, '-');
  const edition = r.edition && (/\bed\.?$/i.test(r.edition) ? r.edition : r.edition + ' ed.');
  const article = r.type === 'article';
  const book = r.type === 'book';
  if (style === 1) {
    const pageRange = pages && (/[,-]/.test(pages) ? 'pp. ' : 'p. ') + pages;
    const imprint = [r.address, r.publisher].filter(Boolean).join(': ');
    if (book) {
      return [sentence(join([author, r.title, edition])),
              sentence(join([imprint, r.volume && 'vol. ' + r.volume, r.year, pageRange]))];
    }
    const title = /[!?]$/.test(r.title) ? r.title : r.title.replace(/\.$/, '') + ',';
    if (r.type === 'incollection')
      return [author + ',', '"' + title + '"', sentence(join(['in ' + r.booktitle, edition, editor])),
              sentence(join([imprint, r.year, r.chapter && 'ch. ' + r.chapter, pageRange]))];
    if (degree)
      return [author + ',', '"' + title + '"', sentence(join([degree, r.school, r.address, r.year]))];
    const venue = article ? r.journal : r.booktitle && 'in ' + r.booktitle;
    return [author + ',', '"' + title + '"', sentence(join([venue,
      !article && imprint, r.volume && 'vol. ' + r.volume,
      r.number && 'no. ' + r.number, article && pageRange, r.year, !article && pageRange]))];
  }
  const start = [sentence(author), r.year + '.'];
  if (r.type === 'incollection')
    return [...start, sentence(r.title), sentence(join(['In ' + r.booktitle, edition, editor])),
            sentence(join([r.publisher, r.address, r.chapter && 'Chapter ' + r.chapter, pages]))];
  if (degree)
    return [...start, sentence(r.title), sentence(degree), sentence(join([r.school, r.address]))];
  if (article) {
    const journal = [r.journal, join([r.volume, r.number])].filter(Boolean).join(' ');
    return [...start, sentence(r.title), sentence(join([journal && journal + ' (' + r.year + ')', pages]))];
  }
  const title = book && edition ? r.title + ' (' + edition + ')' : r.title;
  const proceedings = !book && r.booktitle && 'In ' + r.booktitle;
  const imprint = join([r.publisher, r.address, r.volume && 'Vol. ' + r.volume]);
  if (!imprint && proceedings)
    return [...start, sentence(title), sentence(join([proceedings, pages]))];
  return [...start, sentence(title), sentence(proceedings), sentence(join([imprint, pages]))];
}

export function formatBib(r, chinese = false, mode = 0, style = 0) {
  const journal = [r.journal, r.volume && r.volume + (r.number ? '(' + r.number + ')' : '')]
    .filter(Boolean).join(' ');
  const role = count => chinese ? '编' : count === 1 ? 'Ed.' : 'Eds.';
  const editor = r.editorNames?.length
    ? authorText({author:r.editor, people:r.editorNames}, chinese, mode) +
      (chinese ? '' : ', ') + role(r.editorNames.length) : '';
  const degree = thesisLabel(r, chinese, style);
  const venue = degree ? [degree, r.school, r.address].filter(Boolean).join(chinese ? '，' : ', ') :
    r.type === 'article' ? journal :
    r.type === 'book' ? r.publisher :
    r.type === 'incollection' ? [r.booktitle, editor, r.publisher, r.address,
      r.chapter && (chinese ? '第' + r.chapter + '章' : 'Chapter ' + r.chapter)]
      .filter(Boolean).join(chinese ? '，' : ', ') :
    r.type === 'inproceedings' ? r.booktitle :
    r.type === 'techreport' ? [r.institution, r.number].filter(Boolean).join(', ') :
    r.howpublished || r.publisher;
  const words = chinese
    ? {software:'软件', dataset:'数据集', version:'版本 ', accessed:'访问日期 ', separator:'，', stop:'。'}
    : {software:'Software', dataset:'Data set', version:'version ', accessed:'accessed ', separator:', ', stop:'.'};
  const kind = r.type === 'software' ? words.software : r.type === 'dataset' ? words.dataset : '';
  const details = [kind, r.version && words.version + r.version, venue,
    r.pages && r.pages.replace(/--/g, '-')].filter(Boolean).join(words.separator);
  const sentence = text => text && (/[.!?。！？]$/.test(text) ? text : text + words.stop);
  const doi = (r.doi || '').replace(/^(?:https?:\/\/(?:dx\.)?doi\.org\/|doi:\s*)/i, '');
  const links = [];
  if (doi) links.push('DOI ' + doi);
  const archive = r.archiveprefix || r.eprinttype || '';
  const arxiv = r.eprint && /^arxiv$/i.test(archive) &&
    /^(?:\d{4}\.\d{4,5}|[a-z][a-z.-]*\/\d{7})(?:v[1-9]\d*)?$/i.test(r.eprint)
    ? 'https://arxiv.org/abs/' + r.eprint : '';
  if (arxiv) links.push(arxiv);
  else if (r.eprint) links.push([archive, r.eprint].filter(Boolean).join(' '));
  if (r.url && r.url !== arxiv && !(doi && r.url === 'https://doi.org/' + doi) &&
      !(r.howpublished && r.howpublished.includes(r.url)))
    links.push(r.url);
  const author = authorText(r,chinese,mode) +
    (r.editedBook ? (chinese ? '' : ', ') + role(r.people.length) : '');
  const head = style && !chinese && (degree || ['article','inproceedings','incollection','book'].includes(r.type))
    ? publication(r, author, style, sentence, degree, editor)
    : [author + ' (' + r.year + ')' + words.stop, sentence(r.title), sentence(details)];
  return [...head, sentence(r.note), ...links, r.urldate && (chinese ? '（' : '(') + words.accessed + r.urldate + (chinese ? '）' : ')')]
    .filter(Boolean).join(' ');
}
