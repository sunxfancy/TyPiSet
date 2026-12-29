// typiset build examples/ieee.md review.typs --style examples/ieee.scss --script examples/review.js
// Review preview only. This does not securely anonymize a submission. Check
// acknowledgments, citations, links, images, metadata and supplements yourself.
(function review(source) {
  // Consume only the template preamble and front matter. Leave the entire
  // body (including code examples with literal @author lines) untouched.
  const line = /([^\r\n]*)(\r\n|\n|\r|$)/y;
  const output = [];
  let article = false, title = false, anonymous = false;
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
      output.push(source.slice(start));
      break;
    }
  }
  if (!anonymous) throw Error('Review preview found no @author field after the title');
  return output.join('');
})(markdown);
