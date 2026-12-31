// Plain-text BibTeX reader. Braces protect case and corporate author names.
// No expansion of TeX commands or external files.
import {formatDate} from './i18n.mjs';
export function bibSortFamily(record, key) {
  if (record?.sortname) return String(record.sortname);
  const family = record?.familyNames?.[0];
  if (family) return String(family).replace(/^(?:van|von|de|der|den|du|la|le|ter)\s+/i, '');
  return record?.author || key;
}

export function sortBibKeys(keys, bibliography, mode = 'author') {
  if (mode !== 'author' || !bibliography) return keys;
  return [...keys].sort((a, b) => {
    const ra = bibliography.get(a), rb = bibliography.get(b);
    const normalize = value => String(value || '').toLowerCase();
    const na = normalize(bibSortFamily(ra, a));
    const nb = normalize(bibSortFamily(rb, b));
    const ka = [na, ra?.sortyear || ra?.year || '', ra?.author || '',
      ra?.sorttitle || ra?.title || '', a].join('\x00');
    const kb = [nb, rb?.sortyear || rb?.year || '', rb?.author || '',
      rb?.sorttitle || rb?.title || '', b].join('\x00');
    return ka < kb ? -1 : ka > kb ? 1 : 0;
  });
}

export function readRef(args) {
  const match = /^(\S+)(?:[ \t]+([\s\S]+))?$/.exec(String(args).trim());
  if (!match || !match[2]) throw Error('expected @ref key text');
  const key = match[1], entry = match[2].trimEnd();
  return {key, entry, text: '@ref ' + key + ' ' + entry};
}

export function readBib(source) {
  if (typeof source !== 'string') throw Error('Expected BibTeX text');
  const thesisTypes = new Set(['phdthesis', 'mastersthesis', 'thesis']);
  const knownTypes = new Set([
    'article', 'book', 'mvbook', 'inbook', 'bookinbook', 'suppbook', 'booklet',
    'collection', 'mvcollection', 'incollection', 'suppcollection', 'dataset',
    'manual', 'misc', 'online', 'patent', 'periodical', 'suppperiodical',
    'proceedings', 'mvproceedings', 'inproceedings', 'reference', 'mvreference',
    'inreference', 'report', 'techreport', 'set', 'software', 'thesis',
    'phdthesis', 'mastersthesis', 'unpublished'
  ]);
  const parentTypes = {
    inbook: ['book', 'mvbook'],
    bookinbook: ['book', 'mvbook'],
    suppbook: ['book', 'mvbook'],
    incollection: ['book', 'collection', 'mvcollection', 'mvbook'],
    suppcollection: ['collection', 'mvcollection', 'book'],
    inproceedings: ['proceedings', 'mvproceedings'],
    inreference: ['reference', 'mvreference', 'collection'],
    article: ['periodical'],
    suppperiodical: ['periodical'],
    review: ['article', 'book']
  };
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
  const declaredStrings = new Set();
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
    const result = text.replace(/\\url\{([^{}]*)\}/g, '$1').replace(/[{}]/g, '').replace(/\\([&%_#"])/g, '$1')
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
      if (!name) return;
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
    if (source[pos] !== '@') {
      const next = source.indexOf('@', pos);
      if (next < 0) break;
      pos = next;
    }
    expect('@');
    let type = token(/[a-z]+/iy, 'entry type').toLowerCase();
    if (type !== 'string' && !knownTypes.has(type)) type = 'misc';
    const end = take('{') ? '}' : take('(') ? ')' : null;
    if (!end) fail('Expected { or (');
    if (type === 'string') {
      const name = token(/[a-z_][a-z0-9_.:-]*/iy, 'string name').toLowerCase();
      expect('=');
      const raw = value();
      if (declaredStrings.has(name)) fail('Duplicate string ' + name);
      declaredStrings.add(name);
      strings.set(name, raw);
      take(',');
      expect(end);
      spaces();
      continue;
    }
    const key = token(/[a-z0-9_.:+-]+/iy, 'citation key');
    if (key.length > 92) fail('Citation key too long');
    const duplicate = entries.has(key);
    const location = pos;
    expect(',');
    const fields = Object.create(null);
    const annotations = Object.create(null);
    let authors = '', editors = '';
    while (!take(end)) {
      const field = token(/[a-z][a-z0-9_+-]*/iy, 'field name').toLowerCase();
      expect('=');
      const raw = value();
      if (field.endsWith('+an')) {
        const base = field.slice(0, -3);
        if (!base) fail('Empty annotation field in ' + key);
        if (Object.hasOwn(annotations, field)) fail('Duplicate annotation ' + field + ' in ' + key);
        annotations[field] = plain(raw);
      } else {
        if (Object.hasOwn(fields, field)) {
          if (!take(',')) {
            expect(end);
            break;
          }
          continue;
        }
        if (field === 'author') authors = raw.replace(/\s+/g, ' ').trim();
        if (field === 'editor') editors = raw.replace(/\s+/g, ' ').trim();
        fields[field] = plain(raw);
      }
      if (!take(',')) {
        expect(end);
        break;
      }
    }
    if (!duplicate) entries.set(key, {type, fields, authors, editors, annotations, location});
    spaces();
  }

  const yearFromDate = date => {
    const match = /^(\d{4})(?:-\d{2}(?:-\d{2})?)?(?:\/\d{4}(?:-\d{2}(?:-\d{2})?)?)?$/.exec(date || '');
    return match ? match[1] : undefined;
  };
  const seasons = {spring:'Spring', summer:'Summer', fall:'Fall', autumn:'Autumn', winter:'Winter',
                   '13':'Spring', '14':'Summer', '15':'Fall', '16':'Winter',
                   '21':'Spring', '22':'Summer', '23':'Fall', '24':'Winter'};
  function normalizeDate(fields) {
    if (!fields.date && fields.year && /[-/]/.test(fields.year)) {
      fields.date = fields.year;
      fields.year = yearFromDate(fields.year) || fields.year;
    }
    if (!fields.year && yearFromDate(fields.date)) fields.year = yearFromDate(fields.date);
    if (!fields.year && /^(?:n\.?\s*d\.?|forthcoming|inpress|in press)$/i.test(fields.date || fields.year || ''))
      fields.year = 'n.d.';
    if (fields.month && seasons[String(fields.month).toLowerCase()])
      fields.season = seasons[String(fields.month).toLowerCase()];
    if (fields.date && fields.date.includes('/')) fields.enddate = fields.date.split('/')[1];
    if (fields.date && /^\d{4}-\d{2}/.test(fields.date)) fields.datedisplay = '1';
    if (fields.month && !fields.season) fields.datedisplay = '1';
  }
  // Parent records supply shared metadata only. Resolve after parsing so the
  // parent can follow its children without reordering citations.
  for (const [key, entry] of entries) {
    const {type, fields} = entry;
    let {authors, editors} = entry;
    pos = entry.location;
    normalizeDate(fields);
    if (fields.crossref !== undefined || fields.xdata !== undefined) {
      const parents = parentTypes[type];
      if (!parents && fields.crossref !== undefined) fail('Unexpected crossref in ' + key);
      const parentKey = fields.crossref || fields.xdata;
      const parent = entries.get(parentKey);
      if (fields.crossref !== undefined && !parents.includes(parent?.type))
        fail('Expected ' + parents.join(' or ') + ' ' + fields.crossref + ' for ' + key);
      if (parent) {
        const shared = parent.fields;
        const inherit = (field, value, cost = value?.length) => {
          if (fields[field] !== undefined || !value) return;
          remaining -= cost;
          if (remaining < 0) fail('Expanded bibliography too large');
          fields[field] = value;
        };
        inherit('booktitle', shared.booktitle || shared.title);
        inherit('journaltitle', shared.journaltitle || shared.journal || shared.title);
        inherit('journal', shared.journal || shared.journaltitle);
        inherit('maintitle', shared.maintitle || (parent.type.startsWith('mv') ? shared.title : ''));
        inherit('edition', shared.edition);
        if (fields.editor === undefined && shared.editor) {
          inherit('editor', shared.editor, parent.editors.length);
          editors = parent.editors;
        }
        if (!fields.date) inherit('year', shared.year || yearFromDate(shared.date));
        inherit('date', shared.date);
        for (const field of ['publisher', 'address', 'location', 'volume', 'number', 'series',
                             'month', 'isbn', 'issn', 'volumes', 'pagetotal',
                             'howpublished', 'institution', 'organization', 'school', 'type',
                             'venue', 'eventtitle', 'urldate', 'holder'])
          inherit(field, shared[field]);
      }
    }
    if (type === 'proceedings' || type === 'mvproceedings') {
      if (!fields.title && fields.booktitle) fields.title = fields.booktitle;
      if (!fields.title && !fields.booktitle) fail('Missing proceedings title in ' + key);
      if (fields.year && fields.year !== 'n.d.' && !/^\d{4}$/.test(fields.year))
        fail('Expected four-digit year in ' + key);
    }
    if (type === 'incollection' && !fields.booktitle) fail('Missing booktitle in ' + key);
    const editedBook = ['book', 'mvbook', 'collection', 'mvcollection', 'reference',
                        'mvreference', 'proceedings', 'mvproceedings', 'periodical'].includes(type) &&
                       !fields.author && !!fields.editor;
    if (editedBook) {
      fields.author = fields.editor;
      authors = editors;
    }
    if (!fields.author && fields.organization) {
      fields.author = fields.organization;
      authors = '{' + fields.organization + '}';
    }
    if (!fields.author && fields.holder) {
      fields.author = fields.holder;
      authors = '{' + fields.holder + '}';
    }
    if (!fields.journal && fields.journaltitle) fields.journal = fields.journaltitle;
    if (!fields.address && fields.location) fields.address = fields.location;
    if (!fields.year && yearFromDate(fields.date)) fields.year = yearFromDate(fields.date);
    if (type === 'set') {
      fields.author ||= fields.editor || 'Set';
      authors ||= '{' + fields.author + '}';
      fields.title ||= 'Set';
      fields.year ||= 'n.d.';
    }
    if (type === 'online' || type === 'manual' || type === 'patent' || type === 'booklet' ||
        type === 'proceedings' || type === 'mvproceedings')
      fields.author ||= fields.organization || fields.holder || fields.editor || fields.title;
    fields.author ||= fields.editor || fields.organization || fields.holder || fields.title || key;
    fields.title ||= key;
    fields.year ||= 'n.d.';
    authors ||= fields.author ? '{' + fields.author + '}' : '';
    for (const required of ['author', 'title', 'year'])
      if (!fields[required]) fail('Missing ' + required + ' in ' + key);
    if (fields.year !== 'n.d.' && !/^\d{4}$/.test(fields.year)) {
      const found = /\d{4}/.exec(fields.year);
      fields.year = found ? found[0] : 'n.d.';
    }
    if (type === 'report' || type === 'techreport') {
      fields.school ||= fields.institution;
      fields.address ||= fields.location;
      fields.institution ||= fields.school;
    }
    if (thesisTypes.has(type)) {
      fields.school ||= fields.institution;
      if (!fields.school) fail('Missing school or institution in ' + key);
      fields.address ||= fields.location;
      fields.degree = fields.type;
    }
    const people=authors ? names(authors) : [];
    const editorNames = fields.editor && editors ? names(editors) : [];
    const record = {...fields, type, key, people, editorNames, editedBook,
                    entryType: fields.type, annotations: entry.annotations,
                    familyNames:people.map(p=>p.family)};
    records.push(record);
  }
  const byKey = new Map(records.map(record => [record.key, record]));
  for (const record of records) {
    if (record.type === 'set' && record.entryset) {
      record.members = record.entryset.split(/[\s,]+/).filter(Boolean)
        .map(key => byKey.get(key)).filter(Boolean);
    }
    if (record.related) {
      record.relatedRecords = record.related.split(/[\s,]+/).filter(Boolean)
        .map(key => byKey.get(key)).filter(Boolean);
    }
  }
  return records;
}

export function authorText(r, chinese, mode) {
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
function thesisLabel(r, chinese, style, locale = 'en') {
  if (r.degree) return r.degree;
  if (locale === 'fr') {
    const fr = {phdthesis: 'Thèse de doctorat', mastersthesis: 'Mémoire de master', thesis: 'Thèse'};
    if (fr[r.type]) return fr[r.type];
  }
  if (locale === 'de') {
    const de = {phdthesis: 'Dissertation', mastersthesis: 'Masterarbeit', thesis: 'Abschlussarbeit'};
    if (de[r.type]) return de[r.type];
  }
  const labels = {
    phdthesis: ['Ph.D. thesis', 'Ph.D. dissertation', 'Ph.D. Dissertation', '博士学位论文'],
    mastersthesis: ["Master's thesis", "Master's thesis", "Master's Thesis", '硕士学位论文'],
    thesis: ['Thesis', 'Thesis', 'Thesis', '学位论文'],
  };
  const row = labels[r.type];
  if (!Array.isArray(row)) return '';
  return row[chinese ? 3 : style];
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

const monthNames = {
  en: ['January','February','March','April','May','June','July','August','September','October','November','December'],
  fr: ['janvier','février','mars','avril','mai','juin','juillet','août','septembre','octobre','novembre','décembre'],
  de: ['Januar','Februar','März','April','Mai','Juni','Juli','August','September','Oktober','November','Dezember'],
  es: ['enero','febrero','marzo','abril','mayo','junio','julio','agosto','septiembre','octubre','noviembre','diciembre']
};
const monthIndex = Object.fromEntries(
  ['january','february','march','april','may','june','july','august','september','october','november','december',
   'jan','feb','mar','apr','may','jun','jul','aug','sep','oct','nov','dec']
    .map((name, i) => [name, i % 12]));

function bibWords(locale, chinese) {
  if (chinese) return {software:'软件', dataset:'数据集', version:'版本 ', accessed:'访问日期 ',
    separator:'，', stop:'。', in:'见', editor:'编', patent:'专利', report:'报告',
    related:'相关文献 ', annotation:'注释 ', reprintof:'重印自 ', update:'更新 ',
    by:'由', pages:'页', chapter:'第', vols:'卷',
    booklet:'小册子', misc:'杂项', online:'在线资源', unpublished:'未发表',
    mvbook:'多卷图书', mvcollection:'多卷文集', collection:'文集', proceedings:'会议论文集'};
  if (locale === 'fr') return {software:'Logiciel', dataset:'Jeu de données', version:'version ',
    accessed:'consulté le ', separator:', ', stop:'.', in:'Dans', editor:'éd.', patent:'Brevet',
    report:'Rapport technique', related:'Lié : ', annotation:'Annotation : ', reprintof:'Réimpression de ',
    update:'Mise à jour de ', by:'par', pages:'p.', chapter:'chapitre', vols:'vol.', organization:'Organisation',
    holder:'Titulaire', patentNo:'nᵒ', reportNo:'nᵒ', issn:'ISSN',
    booklet:'Livret', misc:'Divers', online:'Ressource en ligne', unpublished:'Inédit',
    mvbook:'Livre multivolume', mvcollection:'Collection multivolume',
    mvproceedings:'Actes multivolume', mvreference:'Ouvrage de référence multivolume',
    collection:'Collection', reference:'Référence', proceedings:'Actes', periodical:'Périodique',
    suppperiodical:'Supplément de périodique', bookinbook:'Livre dans un livre',
    suppbook:'Supplément de livre', suppcollection:'Supplément de collection', inreference:'Entrée de référence'};
  if (locale === 'es') return {software:'Software', dataset:'Conjunto de datos', version:'versión ',
    accessed:'consultado el ', separator:', ', stop:'.', in:'En', editor:'ed.', patent:'Patente',
    report:'Informe técnico', related:'Relacionado: ', annotation:'Anotación: ', reprintof:'Reimpresión de ',
    update:'Actualización de ', by:'por', pages:'pp.', chapter:'capítulo', vols:'vols.',
    organization:'Organización', holder:'Titular', patentNo:'n.º', reportNo:'n.º', issn:'ISSN',
    booklet:'Folleto', misc:'Miscelánea', online:'Recurso en línea', unpublished:'Inédito',
    mvbook:'Libro multivolumen', mvcollection:'Colección multivolumen',
    mvproceedings:'Actas multivolumen', mvreference:'Obra de referencia multivolumen',
    collection:'Colección', reference:'Referencia', proceedings:'Actas', periodical:'Publicación periódica',
    suppperiodical:'Suplemento periódico', bookinbook:'Libro en libro',
    suppbook:'Suplemento de libro', suppcollection:'Suplemento de colección', inreference:'Entrada de referencia'};
  if (locale === 'de') return {software:'Software', dataset:'Datensatz', version:'Version ',
    accessed:'abgerufen ', separator:', ', stop:'.', in:'In', editor:'Hrsg.', patent:'Patent',
    report:'Bericht', related:'Verwandt: ', annotation:'Annotation: ', reprintof:'Nachdruck von ',
    update:'Aktualisierung von ', by:'von', pages:'S.', chapter:'Kapitel', vols:'Bde.',
    organization:'Organisation', holder:'Inhaber', patentNo:'Nr.', reportNo:'Nr.', issn:'ISSN',
    booklet:'Broschüre', misc:'Verschiedenes', online:'Online-Ressource', unpublished:'Unveröffentlicht',
    mvbook:'Mehrbändiges Buch', mvcollection:'Mehrbändige Sammlung',
    mvproceedings:'Mehrbändige Tagungsbände', mvreference:'Mehrbändiges Nachschlagewerk',
    collection:'Sammlung', reference:'Nachschlagewerk', proceedings:'Tagungsband', periodical:'Periodikum',
    suppperiodical:'Periodikum-Supplement', bookinbook:'Buch im Buch',
    suppbook:'Buch-Supplement', suppcollection:'Sammlungs-Supplement', inreference:'Nachschlageeintrag'};
  return {software:'Software', dataset:'Data set', version:'version ', accessed:'accessed ',
    separator:', ', stop:'.', in:'In', editor:'Ed.', patent:'Patent', report:'Technical report',
    related:'Related ', annotation:'Annotation: ', reprintof:'Reprint of ',
    update:'Update of ', by:'by', pages:'pp.', chapter:'Chapter', vols:'vols.',
    organization:'Organization', holder:'Holder', patentNo:'no.', reportNo:'no.', issn:'ISSN',
    booklet:'Booklet', misc:'Miscellaneous', online:'Online resource', unpublished:'Unpublished',
    mvbook:'Multivolume book', mvcollection:'Multivolume collection',
    mvproceedings:'Multivolume proceedings', mvreference:'Multivolume reference',
    collection:'Collection', reference:'Reference', proceedings:'Proceedings', periodical:'Periodical',
    suppperiodical:'Supplemental periodical', bookinbook:'Book in book',
    suppbook:'Supplemental book', suppcollection:'Supplemental collection', inreference:'In reference'};
}

function dateText(r, locale = 'en') {
  if (r.season && r.year) return r.season + ' ' + r.year;
  if (r.enddate && r.year) return r.year + '/' + String(r.enddate).slice(0, 4);
  if (r.date && /^\d{4}-\d{2}-\d{2}/.test(r.date)) {
    const iso = r.date.slice(0, 10);
    const formatted = formatDate(locale, iso);
    return r.datedisplay ? formatted + ' (' + iso + ')' : formatted;
  }
  if (r.date && /^\d{4}-\d{2}$/.test(r.date)) {
    const month = Number(r.date.slice(5, 7));
    const names = monthNames[locale] || monthNames.en;
    if (month >= 1 && month <= 12) {
      const formatted = names[month - 1] + ' ' + r.date.slice(0, 4);
      return r.datedisplay ? formatted + ' (' + r.date + ')' : formatted;
    }
  }
  if (r.month && r.year && !r.season) {
    const key = String(r.month).toLowerCase();
    const index = monthIndex[key] ?? (/^\d{1,2}$/.test(key) ? Number(key) - 1 : -1);
    const names = monthNames[locale] || monthNames.en;
    if (index >= 0 && index < 12) return names[index] + ' ' + r.year;
    return r.month + ' ' + r.year;
  }
  return r.year;
}

function stampText(r, locale) {
  const text = dateText(r, locale);
  if (r.year !== '\x10') return text;
  const shown = String(text || '');
  if (shown.includes('\x10')) return shown;
  return shown.replace(/\d{4}/, '\x10') || '\x10';
}

function extraFields(r, chinese) {
  const bits = [];
  if (r.pagetotal) bits.push(r.pagetotal + (chinese ? '页' : ' pp.'));
  if (r.isbn) bits.push('ISBN ' + r.isbn);
  if (r.issn) bits.push('ISSN ' + r.issn);
  if (r.isan) bits.push('ISAN ' + r.isan);
  if (r.isrn) bits.push('ISRN ' + r.isrn);
  if (r.iswc) bits.push('ISWC ' + r.iswc);
  if (r.eid) bits.push('eid ' + r.eid);
  return bits;
}

function identifying(r, chinese, editor, degree, words, thesisTypes) {
  const pages = r.pages?.replace(/--/g, '-');
  const loc = r.address || r.location;
  const imprint = [loc, r.publisher].filter(Boolean).join(chinese ? '：' : ': ');
  const journal = [r.journal || r.journaltitle, r.volume && r.volume + (r.number ? '(' + r.number + ')' : '')]
    .filter(Boolean).join(' ');
  const book = r.booktitle || r.maintitle;
  const series = r.series && (r.number && !r.volume ? r.series + ' ' + r.number : r.series);
  const vols = r.volumes && ((chinese ? '共' : '') + r.volumes + (chinese ? '卷' : ' ' + words.vols));
  const chapter = r.chapter && (chinese ? '第' + r.chapter + '章' : words.chapter + ' ' + r.chapter);
  const edition = r.edition && (/\bed\.?$/i.test(r.edition) ? r.edition : r.edition + (chinese ? '' : ' ed.'));
  if (degree && thesisTypes.has(r.type)) return [degree, r.school || r.institution, loc]
    .filter(Boolean).join(words.separator);
  const issn = r.issn && ((words.issn || 'ISSN') + ' ' + r.issn);
  switch (r.type) {
    case 'article':
      return [journal, pages, series].filter(Boolean).join(words.separator);
    case 'suppperiodical':
      return [words.suppperiodical, journal, pages, series].filter(Boolean).join(words.separator);
    case 'book':
      return [edition, r.volume && (chinese ? '第' + r.volume + '卷' : 'vol. ' + r.volume), vols,
              imprint || r.publisher, series].filter(Boolean).join(words.separator);
    case 'mvbook':
    case 'mvcollection':
    case 'mvproceedings':
    case 'mvreference':
      return [words[r.type], r.maintitle, vols, edition, imprint || r.publisher, series]
        .filter(Boolean).join(words.separator);
    case 'collection':
    case 'reference':
    case 'proceedings':
    case 'periodical':
      return [words[r.type], issn, r.issuetitle, edition, r.venue || r.eventtitle, imprint || r.publisher, series, vols]
        .filter(Boolean).join(words.separator);
    case 'inbook':
    case 'incollection':
      return [book && (words.in + ' ' + book), editor, edition, chapter, pages, imprint || r.publisher, series]
        .filter(Boolean).join(words.separator);
    case 'bookinbook':
    case 'suppbook':
    case 'suppcollection':
    case 'inreference':
      return [words[r.type], book && (words.in + ' ' + book), editor, edition, chapter, pages,
              imprint || r.publisher, series].filter(Boolean).join(words.separator);
    case 'inproceedings':
      return [book, editor, r.venue || r.eventtitle, pages,
              imprint || r.publisher, series].filter(Boolean).join(words.separator);
    case 'booklet':
      return [words.booklet, r.howpublished, loc, r.publisher].filter(Boolean).join(words.separator);
    case 'manual':
      return [r.organization && (words.organization + ': ' + r.organization),
              r.version && words.version + r.version, loc, r.publisher, r.howpublished]
        .filter(Boolean).join(words.separator);
    case 'misc':
      return [words.misc, r.howpublished, r.organization, loc, r.publisher].filter(Boolean).join(words.separator);
    case 'online':
      return [words.online, r.organization, r.url, r.urldate && words.accessed + r.urldate]
        .filter(Boolean).join(words.separator);
    case 'patent':
      return [words.patent, r.number && (words.patentNo + ' ' + r.number),
              r.holder && (words.holder + ': ' + r.holder), loc || r.address]
        .filter(Boolean).join(words.separator);
    case 'report':
    case 'techreport': {
      const reportLabel =
        r.entryType && !/^technical report$/i.test(String(r.entryType))
          ? r.entryType
          : words.report;
      return [reportLabel, r.number && (words.reportNo + ' ' + r.number),
              r.institution || r.school, loc]
        .filter(Boolean).join(words.separator);
    }
    case 'software':
      return [words.software, r.version && words.version + r.version,
              r.organization && r.organization !== r.author ? r.organization : '', r.publisher]
        .filter(Boolean).join(words.separator);
    case 'dataset':
      return [words.dataset, r.version && words.version + r.version,
              r.organization && r.organization !== r.author ? r.organization : '', r.publisher]
        .filter(Boolean).join(words.separator);
    case 'unpublished':
      return [words.unpublished, r.howpublished, r.note, r.organization].filter(Boolean).join(words.separator);
    case 'set':
      return '';
    default:
      return [words[r.type], r.howpublished || r.publisher, r.organization, pages].filter(Boolean)
        .join(words.separator);
  }
}

function relatedText(r, chinese, locale, words) {
  if (!r.related && !r.relatedRecords?.length) return '';
  const kind = String(r.relatedtype || '').toLowerCase();
  const lead = kind === 'reprintof' || kind === 'reprintfrom' ? words.reprintof
    : kind === 'update' || kind === 'updates' ? words.update
    : words.related;
  const items = (r.relatedRecords?.length ? r.relatedRecords : []).map(item => {
    const who = item.author || item.editor || '';
    return [who, item.title].filter(Boolean).join(', ');
  });
  const body = items.length ? items.join('; ') : r.related;
  return lead + body + (r.relatedstring ? ' (' + r.relatedstring + ')' : '');
}

function dataAnnotationLabel(field, value) {
  const base = field.replace(/\+an$/, '');
  const name = base ? base.replace(/_/g, ' ') : 'data';
  const role = /^(\d+)=(.+)$/.exec(String(value || '').trim());
  const body = role ? role[2] : value;
  return name + ' annotation: ' + body;
}

function annotationText(r, words) {
  const bits = [];
  if (r.annotation) bits.push(r.annotation);
  if (r.annotations) {
    for (const [field, value] of Object.entries(r.annotations)) {
      if (!value) continue;
      bits.push(field.endsWith('+an') ? dataAnnotationLabel(field, value) : field + '=' + value);
    }
  }
  return bits.length ? words.annotation + bits.join('; ') : '';
}

export function formatBib(r, chinese = false, mode = 0, style = 0, locale) {
  locale = locale || (chinese ? 'zh-CN' : 'en');
  chinese = chinese || locale === 'zh-CN' || locale === 'zh-TW';
  const words = bibWords(locale, chinese);
  const role = count => chinese ? '编' : count === 1 ? 'Ed.' : 'Eds.';
  const editor = r.editorNames?.length && !r.editedBook
    ? authorText({author:r.editor, people:r.editorNames}, chinese, mode) +
      (chinese ? '' : ', ') + role(r.editorNames.length) : '';
  const thesisTypes = new Set(['phdthesis', 'mastersthesis', 'thesis']);
  const degree = thesisLabel(r, chinese, style > 2 ? 0 : style, locale);
  const details = identifying(r, chinese, editor, degree, words, thesisTypes);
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
  if (r.url && r.type !== 'online' && r.url !== arxiv && !(doi && r.url === 'https://doi.org/' + doi) &&
      !(r.howpublished && r.howpublished.includes(r.url)))
    links.push(r.url);
  const author = authorText(r,chinese,mode) +
    (r.editedBook ? (chinese ? '' : ', ') + role(r.people.length) : '');
  const when = stampText(r, locale);
  const stamped = when && when !== r.year ? when : r.year;
  const venue = details;
  let head;
  if (style === 3 && !chinese) {
    head = [sentence(author), sentence(r.title), sentence([details, stamped].filter(Boolean).join(words.separator))];
  } else if (style === 4 && !chinese) {
    head = [author + '. ' + (r.title || '') + '.', sentence([details, stamped].filter(Boolean).join(', '))];
  } else if (style === 5 && !chinese) {
    head = [sentence(author), stamped + '.', sentence(r.title), sentence(details)];
  } else if (style && style < 3 && !chinese && (degree || ['article','inproceedings','incollection','book'].includes(r.type))) {
    head = publication(r, author, style, sentence, degree, editor);
  } else if (style && style < 3 && !chinese) {
    head = style === 1
      ? [author + ',', '"' + String(r.title || '').replace(/\.$/, '') + ',"', sentence([details, stamped].filter(Boolean).join(', '))]
      : [sentence(author), sentence(r.title), sentence([details, stamped].filter(Boolean).join(', '))];
  } else if (r.type === 'set') {
    head = [sentence(author + ' (' + stamped + ')' + words.stop), sentence(r.title)];
  } else {
    head = [author + ' (' + stamped + ')' + words.stop, sentence(r.title), sentence(details)];
  }
  const extras = extraFields(r, chinese);
  const related = relatedText(r, chinese, locale, words);
  const memberSep = '\u2029';
  const members = r.type === 'set' && r.members?.length
    ? r.members.map(member => formatBib(member, chinese, mode, style, locale)).join(memberSep)
    : '';
  const set = r.entryset && r.type !== 'set' ? (chinese ? '属于 ' : 'In set ') + r.entryset : '';
  const unpublishedNote = r.type === 'unpublished' ? '' : r.note;
  const body = [...head, sentence(unpublishedNote), sentence(r.addendum), sentence(annotationText(r, words)),
                extras.length ? sentence(extras.join(words.separator)) : '', sentence(related), sentence(set),
                ...links, r.urldate && r.type !== 'online' && (chinese ? '（' : '(') + words.accessed + r.urldate + (chinese ? '）' : ')')]
    .filter(Boolean).join(' ');
  return members ? (body ? body + memberSep + members : members) : body;
}

export const bibStyles = {
  default: 0, ieee: 1, acm: 2, alphabetic: 3, numeric: 4, authoryear: 5, verbose: 3
};
