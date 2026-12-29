// The host grammar consumes headers only. Package bodies and listing contents
// remain opaque, including indentation, until their own parser receives them.
class Cursor {
  constructor(text, line, offset = 0) {
    this.text = text;
    this.line = line;
    this.pos = offset;
  }
  get ch() { return this.text[this.pos]; }
  get done() { return this.pos === this.text.length; }
  fail(message) {
    throw Error('line ' + this.line + ', column ' + (this.pos + 1) + ': ' + message);
  }
  space() {
    const start = this.pos;
    while (this.ch === ' ' || this.ch === '\t') this.pos++;
    return this.pos !== start;
  }
  take(token) {
    if (!this.text.startsWith(token, this.pos)) return false;
    this.pos += token.length;
    return true;
  }
  word() {
    const begin = this.pos;
    while (!this.done && this.ch !== ' ' && this.ch !== '\t' && this.ch !== '=') this.pos++;
    if (begin === this.pos) this.fail('expected a name or value');
    return this.text.slice(begin, this.pos);
  }
  command() {
    const name = this.word();
    if (!/^[a-z][\w-]*(?:\.[a-z][\w-]*)?$/.test(name)) this.fail('invalid command name');
    if (!this.done && !this.space()) this.fail('expected whitespace after command');
    return name;
  }
  quoted() {
    const quote = this.ch;
    if (quote !== '"' && quote !== "'") this.fail('expected quoted value');
    const start = ++this.pos;
    while (!this.done && this.ch !== quote) this.pos++;
    if (this.done) this.fail('unterminated quoted value');
    return this.text.slice(start, this.pos++);
  }
}

export function readHeader(source, line) {
  const c = new Cursor(source, line);
  c.space();
  const indent = source.slice(0, c.pos);
  const fence = c.take(':::');
  if (!fence && !c.take('@')) {
    const text = source.slice(c.pos);
    if (/^#{1,6}[ \t]/.test(text))
      return {text: text.replace(/^(#{1,6})[ \t]+/, '$1 ').trimEnd()};
    if (/^(?:\||!\[|\$\$|\\\[)/.test(text)) return {text: text.trimEnd()};
    return {text: source};
  }
  if (fence) c.space();
  let name = c.command();
  const file = !fence && name === 'document';
  if (file) name = c.command();
  const offset = c.pos;
  let args = source.slice(offset).trimEnd();
  if (!file && !fence) {
    if (name === 'article' && args && args !== 'zh-CN') c.fail('expected @article [zh-CN]');
    if (name === 'page') {
      const fields = [];
      for (const key of ['width', 'height', 'margin', 'columns', 'size']) {
        const start = c.pos;
        while (!c.done && c.ch >= '0' && c.ch <= '9') c.pos++;
        if (c.pos === start || (!c.done && c.ch !== ' ' && c.ch !== '\t'))
          c.fail('expected unsigned integer for @page ' + key);
        const field = source.slice(start, c.pos);
        if (Number(field) > 2147483647) c.fail('@page ' + key + ' out of range');
        fields.push(field);
        c.space();
      }
      if (!c.done) c.fail('trailing @page field');
      args = fields.join(' ');
    }
    if (name === 'ref') args = args.replace(/^(\S+)[ \t]+/, '$1 ');
  }
  const text = '@' + name + (args ? ' ' + args : '');
  return {indent, name, file, fence, args, text, offset};
}

export function readOptions(source, line, offset) {
  const c = new Cursor(source, line, offset);
  const target = c.command();
  const pairs = [];
  while (!c.done) {
    const key = c.word();
    if (!/^[a-z]+$/.test(key)) c.fail('invalid option name');
    c.space();
    if (!c.take('=')) c.fail('expected = after ' + key);
    c.space();
    const quoted = c.ch === '"' || c.ch === "'";
    const value = quoted ? c.quoted() : c.word();
    if (!c.done && !c.space()) c.fail('expected whitespace between options');
    pairs.push([key, !quoted && value === 'false' ? false : value]);
  }
  if (!pairs.length) c.fail('expected @set command key=value');
  return {target, pairs};
}

// Returns a half-open range. Only a real tag start enters the XML grammar;
// comparisons such as "x < y" and TeX spans are ordinary document text.
export function readTag(text, line, start) {
  if (text[start] !== '<') return null;
  const c = new Cursor(text, line, start + 1);
  const close = c.take('/');
  if (!c.ch || !/[A-Za-z_]/.test(c.ch)) return null;
  function identifier() {
    const begin = c.pos;
    while (!c.done && /[\w:-]/.test(c.ch)) c.pos++;
    if (begin === c.pos) c.fail('expected XML name');
    return text.slice(begin, c.pos);
  }
  const name = identifier();
  const attributes = Object.create(null);
  for (;;) {
    const spaced = c.space();
    if (c.take('>')) return {name, attributes, close, single:false, end:c.pos};
    if (!close && c.take('/>')) return {name, attributes, close, single:true, end:c.pos};
    if (close || !spaced) c.fail('expected > after ' + name);
    const key = identifier();
    if (Object.hasOwn(attributes, key)) c.fail('duplicate attribute ' + key);
    c.space();
    if (!c.take('=')) c.fail('expected = after ' + key);
    c.space();
    const value = c.quoted();
    if (value.includes('<')) c.fail('unexpected < in attribute');
    attributes[key] = value;
  }
}

export function inlineTags(text, line, prose, render, reference) {
  let from = 0, result = '', open;
  for (let i = 0; i < text.length;) {
    if (text.startsWith('\\$', i)) { i += 2; continue; }
    if (text[i] === '$' || text.startsWith('\\(', i)) {
      const delimiter = text[i] === '$' ? '$' : '\\)';
      const end = text.indexOf(delimiter, i + delimiter.length);
      if (end !== -1) { i = end + delimiter.length; continue; }
      if (delimiter !== '$') throw Error('line ' + line + ': unclosed inline equation');
    }
    if (text[i] !== '<') { i++; continue; }
    const tag = readTag(text, line, i);
    if (!tag) { i++; continue; }
    const fail = msg => { throw Error('line ' + line + ', column ' + (i+1) + ': ' + msg); };
    if (tag.close) {
      if (!open || open.name !== tag.name) fail('mismatched XML close ' + tag.name);
      result += render('', text.slice(open.end, i), open.name, open.attributes);
      open = null;
    } else {
      if (open) fail('nested inline XML is not supported');
      result += prose(text.slice(from, i));
      if (tag.name === 'ref') {
        const id = tag.attributes.target;
        if (!tag.single || Object.keys(tag.attributes).length !== 1 ||
            !id || !/^[\w:.-]{1,96}$/.test(id)) fail('expected <ref target="id"/>');
        result += reference(id);
      } else if (tag.single) {
        fail('empty inline element ' + tag.name);
      } else open = tag;
    }
    from = i = tag.end;
  }
  if (open) throw Error('line ' + line + ': unclosed inline element ' + open.name);
  return result + prose(text.slice(from));
}
