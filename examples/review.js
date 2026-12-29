// typiset build examples/ieee.md review.typs --style examples/ieee.scss --script examples/review.js
// Review preview only. This does not securely anonymize a submission. Check
// acknowledgments, citations, links, images, metadata and supplements yourself.
(function review(source) {
  // Only explicit section IDs opt in. Literal headings inside DSL fences
  // and display math are data, not boundaries. Keep global definitions.
  function reviewBody(body) {
    const rows = /([^\r\n]*)(\r\n|\n|\r|$)/y;
    let closing = '', hidden = false;
    while (rows.lastIndex < body.length) {
      const [raw, content, ending] = rows.exec(body);
      const text = content.trimEnd();
      if (closing) {
        if (closing.endsWith(':::') ? text === closing : text.endsWith(closing)) closing = '';
      } else if (/^\s*:::\s*\w/.test(text)) {
        closing = text.slice(0, text.indexOf(':::') + 3);
      } else if (text.startsWith('$$') || text.startsWith('\\[')) {
        const end = text.startsWith('$$') ? '$$' : '\\]';
        if (!text.slice(2).endsWith(end)) closing = end;
      } else if (/^##[ \t]+/.test(text)) {
        hidden = /[ \t]+\{#acknowledgments\}$/.test(text);
        if (hidden) {
          output.push((chinese ? '## 致谢' : '## Acknowledgments') + ' {#acknowledgments}' + ending,
                      (chinese ? '匿名评审期间暂不公开。' : 'Withheld for anonymous review.') + ending);
          continue;
        }
      } else if (hidden && /^(?:@ref[ \t]|\[\^[^\]]+\]:)/.test(text)) {
        output.push(raw);
        continue;
      }
      output.push(hidden ? ending : raw);
    }
    if (closing) throw Error('Review preview found an unclosed body block');
  }
  const line = /([^\r\n]*)(\r\n|\n|\r|$)/y;
  const output = [];
  let chinese = false, article = false, title = false, anonymous = false;
  while (line.lastIndex < source.length) {
    const start = line.lastIndex;
    const [raw, content, ending] = line.exec(source);
    const field = content.trim();
    if (!field) {
      output.push(raw);
      continue;
    }
    if (!title) {
      if (!article && /^@import[ \t]/.test(field)) {
        output.push(raw);
        continue;
      }
      if (!article && /^@article(?:[ \t]+zh-CN)?$/.test(field)) {
        article = true;
        chinese = field.endsWith('zh-CN');
      } else if (article && /^#[ \t]/.test(field)) {
        title = true;
      } else if (!article || !/^@(cite-style|page|set)[ \t]/.test(field)) {
        throw Error('Review preview requires the article template preamble and title');
      }
      output.push(raw);
      continue;
    }
    if (/^@author[ \t]/.test(field)) {
      if (!anonymous) output.push('@author Anonymous Author(s)' + ending);
      anonymous = true;
    } else if (/^@affiliation[ \t]/.test(field)) {
      continue;
    } else if (/^<publication>.*<\/publication>$/.test(field)) {
      // The ACM reference-format line repeats the authors and affiliation.
      continue;
    } else if (/^@(abstract|keywords)[ \t]/.test(field) ||
               /^<concepts>.*<\/concepts>$/.test(field)) {
      output.push(raw);
    } else {
      reviewBody(source.slice(start));
      break;
    }
  }
  if (!anonymous) throw Error('Review preview found no @author field after the title');
  return output.join('');
})(markdown);
