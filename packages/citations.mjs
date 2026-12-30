import {authorList} from './i18n.mjs';

// Citation syntax belongs to this package: @cite-style, [@key] and [+@key].
export function readCiteStyle(args) {
  const style = args.trim();
  if (style === 'numeric' || style === 'author-year') return style;
  if (style === 'numeric-compressed' || style === 'numeric compact') return 'numeric';
  throw Error('Expected numeric or author-year');
}

export function readCiteOptions(args) {
  const options = {
    fullFirst: false,
    compress: false,
    parens: false,
    square: false,
    maxNames: 2
  };
  const text = String(args || '').trim();
  if (!text) return options;
  for (const part of text.split(/[\s,]+/).filter(Boolean)) {
    if (part === 'full-first' || part === 'first-full') options.fullFirst = true;
    else if (part === 'compress' || part === 'compressed') options.compress = true;
    else if (part === 'parens' || part === 'round') {
      options.parens = true;
      options.square = false;
    } else if (part === 'square') {
      options.square = true;
      options.parens = false;
    } else if (part === 'backref' || part === 'backrefs') options.backref = true;
    else throw Error('Unknown citation option ' + part);
  }
  return options;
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

function titled(names, capital) {
  if (!capital) return names;
  return names.map(name => name ? name[0].toUpperCase() + name.slice(1) : name);
}

function capitaliseName(name, enabled) {
  if (!enabled || !name) return name;
  return name.replace(/\b[a-z]/g, letter => letter.toUpperCase());
}

function peopleNames(record, locale, extra) {
  const names = record.people.map(({given, family, suffix}) =>
    (given ? given + ' ' : '') + family + (suffix ? ', ' + suffix : ''));
  const text = names.length < 3 ? names.join(' and ')
    : names.slice(0, -1).join(', ') + ', and ' + names.at(-1);
  return capitaliseName(text, extra.capital);
}

function citeAuthors(record, key, locale, extra, narrative) {
  const alias = extra.alias || extra.aliases?.get(key);
  if (alias && !extra.skipAlias && !extra.bare && !extra.capital) return alias;
  const narrativeFull = narrative && extra.fullFirst && !extra.seenNarrative?.has(key) &&
    !extra.seenShorten?.has(key);
  if (extra.givenNames && !narrative && record.people?.length)
    return peopleNames(record, locale, extra);
  if (narrativeFull && record.people?.length)
    return peopleNames(record, locale, extra);
  const listFull = extra.full || extra.fullFirst && !extra.seen?.has(key);
  const names = titled(familyNames(record, key), extra.capital);
  return authorList(locale, names, {full: listFull});
}

function brackets(extra) {
  return extra.square ? ['[', ']'] : ['(', ')'];
}

export function cite(records, style, key, narrative = false, locale = 'en', part = '', extra = {}) {
  const record = records.find(item => item.key === key);
  if (!record) throw Error('Undefined citation ' + key);
  const full = extra.full || extra.fullFirst && !extra.seen?.has(key);
  const authorExtra = part === 'author' ? {...extra, skipAlias: true} : extra;
  const authors = citeAuthors(record, key, locale, authorExtra, narrative);
  const shown = authors;
  const [open, close] = brackets(extra);
  if (part === 'author' || part === 'year') {
    if (!record.author || !record.year) throw Error('Missing author or year for ' + key);
    return part === 'year' ? open + record.year + close : shown;
  }
  if (part === 'alias') {
    const alias = extra.alias || extra.aliases?.get(key);
    if (!alias) throw Error('Missing citation alias for ' + key);
    return extra.bare ? alias + ', ' + record.year : open + alias + ', ' + record.year + close;
  }
  if (style !== 'author-year') throw Error('Unsupported citation style ' + style);
  if (!record.author || !record.year) throw Error('Missing author or year for ' + key);
  if (extra.bare) return shown + ', ' + record.year;
  return narrative ? shown + ' ' + open + record.year + close :
    open + shown + ', ' + record.year + close;
}

const citePattern = /\[((?:[^\[\]@]{1,40}?)\s+)?(\+@|@\^|!@|##@|@)([\w:.+-]+)(\*)?(?:\s+(author|year|full|alt|cap|alias))?(?:\s*\|\s*([^\[\]]+))?\]/g;

export function expandInline(source, {citationStyle, bibliography, locale, render, check, options = {}, aliases, seen, seenNarrative, seenShorten}) {
  return source.replace(citePattern, (all, prenote, sigil, id, star, part, post) => {
    const narrative = sigil === '+@' || sigil === '##@';
    const local = sigil === '@^';
    const capital = sigil === '!@' || sigil === '##@' || part === 'cap';
    const bare = sigil === '!@' || part === 'alt';
    const full = !!star || part === 'full';
    const mode = part === 'author' || part === 'year' || part === 'alias' ? part : '';
    const fancy = !!(prenote || post || star || part || local || bare || capital || narrative);
    // Default numeric citations stay as [@key] for the article compiler,
    // including manuscripts that only declare @ref rows.
    if (citationStyle !== 'author-year' && !fancy)
      return render(id, all, 'ref', '', 'bib:' + id);
    const record = bibliography.get(id);
    check(record, 'missing BibTeX record ' + id);
    const extra = {
      aliases, seen, seenNarrative, seenShorten, full, fullFirst: options.fullFirst, capital, bare,
      givenNames: part === 'full' && !mode, square: !!options.square, alias: aliases?.get(id),
      partAlias: part === 'alias'
    };
    let value;
    if (mode) {
      check(!narrative, 'Author and year citations do not use +@');
      value = '[@' + id + ']' + cite([record], citationStyle === 'author-year' ? citationStyle : 'author-year',
                                    id, false, locale, mode, extra);
    } else if (local) {
      value = cite([record], 'author-year', id, narrative, locale, '', extra);
    } else if (citationStyle === 'author-year' || bare) {
      check(!narrative || citationStyle === 'author-year',
            'Narrative citations require @cite-style author-year');
      value = '[@' + id + ']' + cite([record], 'author-year', id, narrative && !bare, locale, '', extra);
    } else {
      check(!narrative && !bare, 'Narrative citations require @cite-style author-year');
      value = '[@' + id + ']';
    }
    if (post) {
      const note = post.trim();
      const page = /^(p{1,2})\.\s*([1-9]\d{0,6})(?:\s*[-\u2013]\s*([1-9]\d{0,6}))?$/.exec(note);
      if (page) {
        check(page[3] ? page[1] === 'pp' && +page[3] > +page[2] : page[1] === 'p',
              'invalid page locator for ' + id);
      }
      const locator = page
        ? page[1] + '. ' + page[2] + (page[3] ? '-' + page[3] : '')
        : note;
      if ((citationStyle === 'author-year' || local || bare) && (value.endsWith(')') || value.endsWith(']')))
        value = value.slice(0, -1) + ', ' + locator + value.slice(-1);
      else if (value.includes('[@' + id + ']'))
        value = value.replace('[@' + id + ']', '[@' + id + ', ' + locator + ']');
      else value += ', ' + locator;
    }
    if (seen && (citationStyle === 'author-year' || local || options.fullFirst)) seen.add(id);
    if (seenShorten && !(extra.givenNames && !narrative)) seenShorten.add(id);
    if (narrative && seenNarrative && options.fullFirst) seenNarrative.add(id);
    const linked = render(id, value, 'ref', '', local ? id : 'bib:' + id);
    return prenote ? prenote + linked : linked;
  });
}
