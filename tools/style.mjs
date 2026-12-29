import { writeFileSync } from 'node:fs';
import { extname } from 'node:path';
import * as sass from 'sass';
import postcss from 'postcss';

function compileProfiles(file) {
  if (!['.scss', '.sass'].includes(extname(file))) {
    throw new Error('Expected a .scss or .sass stylesheet');
  }
  const { css } = sass.compile(file, { style: 'expanded' });
  const root = postcss.parse(css, { from: file });
  const profiles = [];
  for (const page of root.nodes) {
    if (page.type === 'comment') continue;
    if (page.type !== 'atrule' || page.name !== 'page' || !page.nodes ||
        !/^(?:[a-zA-Z_][\w-]*)?$/.test(page.params)) {
      throw page.error('Expected @page with an optional profile name');
    }
    const fields = new Map();
    for (const decl of page.nodes) {
      if (decl.type === 'comment') continue;
      if (decl.type !== 'decl' || decl.important ||
          !['size', 'margin', 'column-count', 'font-size'].includes(decl.prop)) {
        throw decl.error('Unsupported page declaration: ' + decl.toString());
      }
      if (fields.has(decl.prop)) throw decl.error('Duplicate ' + decl.prop);
      fields.set(decl.prop, decl.value);
    }
    function read(key, pattern) {
      const match = pattern.exec(fields.get(key) ?? '');
      if (!match) throw page.error('Missing or invalid ' + key + ' (expected integer pt lengths or unitless count)');
      return match.slice(1);
    }
    profiles.push([
      ...read('size', /^(\d+)pt\s+(\d+)pt$/),
      ...read('margin', /^(\d+)pt$/),
      ...read('column-count', /^(\d+)$/),
      ...read('font-size', /^(\d+)pt$/),
    ].join(' '));
  }
  if (!profiles.length || profiles.length > 256) throw new Error('Expected 1 to 256 page profiles');
  return profiles.join('\n') + '\n';
}

try {
  writeFileSync(process.argv[3], compileProfiles(process.argv[2]), { flag: 'wx' });
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
