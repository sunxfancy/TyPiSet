// Keep the counter inside the import factory so independent documents restart at 1.
typiset.module('align', () => {
  let next = 1;

  function split(tex) {
    let braces = 0, axis = -1, equal = -1;
    const environments = [];
    for (let i = 0; i < tex.length; i++) {
      const ch = tex[i];
      if (ch === '\\') {
        const env = /^\\(begin|end)\{([A-Za-z*]+)\}/.exec(tex.slice(i));
        if (env) {
          if (env[1] === 'begin') environments.push(env[2]);
          else if (environments.pop() !== env[2]) throw Error('Mismatched math environment');
          i += env[0].length - 1;
        } else {
          // A literal \&, \{ or \} must not affect the alignment scan.
          if (/^\\(?:label|tag)\s*\{/.test(tex.slice(i)))
            throw Error('Use a leading #id for row references');
          i++;
        }
      } else if (ch === '{') braces++;
      else if (ch === '}') {
        if (--braces < 0) throw Error('Unexpected closing brace');
      } else if (!braces && !environments.length) {
        if (ch === '&') {
          if (axis >= 0) throw Error('Use only one alignment point per row');
          axis = i;
        } else if (ch === '=' && equal < 0) equal = i;
      }
    }
    if (braces || environments.length) throw Error('Unclosed math group');
    if (axis < 0 && equal < 0) throw Error('Expected = or an explicit & alignment point');
    const left = tex.slice(0, axis < 0 ? equal : axis).trim();
    const right = tex.slice(axis < 0 ? equal : axis + 1).trim();
    if (!left || !right || right === '=') throw Error('Expected both sides of the equation');
    return [left, right];
  }

  return {
    align: {
      label: 'System', counter: 'system', document: true,
      parse({title, anchor, body, reference, locale}, node) {
        const out = [], ids = new Set([anchor]);
        if (anchor || title) out.push(node.heading(reference + (title ? '. ' + title : '')));
        if (!body.trim()) throw Error('Expected one equation per line');
        for (const [index, raw] of body.split('\n').entries()) {
          let tex = raw.trim(), id = '';
          if (!tex) continue;
          try {
            if (tex.startsWith('#')) {
              const m = /^#([\w:.-]{1,96})\s+(.+)$/.exec(tex);
              if (!m) throw Error('Expected #id followed by an equation');
              id = m[1];
              if (ids.has(id)) throw Error('Duplicate anchor ' + id);
              ids.add(id);
              tex = m[2];
            }
            if (tex.length > 8192 || tex.includes('$'))
              throw Error('Use a bare math expression up to 8192 characters');
            const [left, right] = split(tex);
            const number = next++;
            out.push(node.aligned(left, right, {id, number, reference: (locale==='zh-CN'?'公式 ':'Equation ') + number}));
          } catch (error) {
            throw Error('row ' + (index + 1) + ': ' + error.message);
          }
        }
        return out;
      }
    }
  };
});
