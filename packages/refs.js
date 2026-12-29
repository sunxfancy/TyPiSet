// A group is an inline list of existing anchors, not a second counter system.
(() => {
  function join(items, chinese) {
    if (chinese) return items.join('、');
    if (items.length < 2) return items.join('');
    if (items.length === 2) return items.join(' and ');
    return items.slice(0, -1).join(', ') + ', and ' + items.at(-1);
  }

  function plural(name) {
    if (/sis$/.test(name)) return name.slice(0, -2) + 'es';
    if (/[^aeiou]y$/i.test(name)) return name.slice(0, -1) + 'ies';
    return name + (/(s|x|z|ch|sh)$/i.test(name) ? 'es' : 's');
  }

  function compare(a, b) {
    for (let i = 0; i < Math.min(a.parts.length, b.parts.length); i++) {
      const delta = a.parts[i] - b.parts[i];
      if (delta) return delta;
    }
    return a.parts.length - b.parts.length;
  }

  function formatGroup(group, render, chinese) {
    const {name, items} = group;
    if (items.length === 1) return render(items[0].id, items[0].label);
    items.sort(compare);
    const fragments = [];
    for (let i = 0; i < items.length;) {
      const start = items[i];
      let last = i;
      while (last + 1 < items.length && items[last + 1].prefix === start.prefix &&
             items[last + 1].ordinal === items[last].ordinal + 1) last++;
      const prefix = i === 0 ? (chinese ? name : plural(name)) + ' ' : '';
      let fragment = render(start.id, prefix + start.number);
      // Each visible endpoint has its own target. Two numbers stay explicit.
      if (last - i >= 2) {
        fragment += '-' + render(items[last].id, items[last].number);
        i = last;
      }
      fragments.push(fragment);
      i++;
    }
    return join(fragments, chinese);
  }

  globalThis.__smartRefs = (text, labels, render, chinese=false) => {
    if (!/^\[#[\w:.-]+(?:\s*,\s*#[\w:.-]+)+\]$/.test(text))
      throw Error('Invalid reference group ' + text);
    const ids = new Set(text.slice(2, -1).split(/\s*,\s*#/));
    const groups = new Map();
    for (const id of ids) {
      if (!labels.has(id)) throw Error('unknown anchor ' + id);
      const label = labels.get(id);
      const match = /^(.+?) (\d{1,9}(?:\.\d{1,9})*)$/.exec(label);
      if (!match) {
        // Unnumbered titles must remain independent, even when text repeats.
        groups.set(Symbol(), {items:[{id, label}]});
        continue;
      }
      const [,name,number] = match;
      if (!groups.has(name)) groups.set(name, {name, items:[]});
      const parts = number.split('.').map(Number);
      const prefix = number.slice(0, number.lastIndexOf('.') + 1);
      groups.get(name).items.push({id,label,number,parts,prefix,ordinal:parts.at(-1)});
    }
    return join(Array.from(groups.values(), group => formatGroup(group, render, chinese)), chinese);
  };
})();
