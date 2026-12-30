import {heading, t} from './i18n.mjs';

export default {
  align: {
    label: 'System', counter: 'system', document: true,
    parse({title, anchor, body, reference, locale, equationStart}, node) {
      let next = equationStart;
      const out = [], ids = new Set([anchor]);
      if (anchor || title) out.push(node.heading(heading(locale, reference, title)));
      if (!body.trim()) throw Error('Expected one equation per line');
      for (const [index, raw] of body.split('\n').entries()) {
        let tex = typiset.math.stripComment(raw).trim(), id = '';
        if (!tex) continue;
        try {
          if (tex.startsWith('#')) {
            const m = /^#([\w:.-]{1,96})\s+(.+)$/.exec(tex);
            if (!m) throw Error('Expected #id followed by an equation');
            id = m[1];
            tex = m[2];
          }
          if (tex.length > 8192 || tex.includes('$'))
            throw Error('Use a bare math expression up to 8192 characters');
          const {left, right, numbered, label} = typiset.math.splitAligned(tex);
          if (label && id) throw Error('Use only one row label');
          id = label || id;
          if (id && ids.has(id)) throw Error('Duplicate anchor ' + id);
          if (id) ids.add(id);
          if (!numbered && id) throw Error('An unnumbered row cannot have an #id');
          const number = numbered ? next++ : 0;
          out.push(node.aligned(left, right, {id, number, reference: numbered ? t(locale,'Equation') + number : ''}));
        } catch (error) {
          throw Error('row ' + (index + 1) + ': ' + error.message);
        }
      }
      if (!out.some(item => item.type === 'aligned')) throw Error('Expected one equation per line');
      return out;
    }
  }
};
