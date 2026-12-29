typiset.module('figures', () => {
  const numbering = {label:'Figure', counter:'figure'};

  function caption(reference, title) {
    return title ? reference + '. ' + title : reference;
  }

  function fields(line) {
    const values = line.split('|').map(s => s.trim());
    if (!values[0] || /[\x00-\x1f]/.test(values[0]))
      throw Error('Expected a relative image path');
    return values;
  }

  const figure = {
    ...numbering,
    parse({title, body, reference}, node) {
      const line = body.trim();
      if (line.includes('\n')) throw Error('Expected one image line');
      const [path, ...options] = fields(line);
      const seen = new Set();
      let width = 100, crop = null, top = false;
      for (const option of options) {
        const match = /^(width|crop|caption)\s*=\s*(.+)$/.exec(option);
        if (!match) throw Error('Invalid figure option ' + option);
        const [,key,value] = match;
        if (seen.has(key)) throw Error('Duplicate figure option ' + key);
        seen.add(key);
        if (key === 'width') {
          if (!/^(?:[1-9]\d?|100)%$/.test(value))
            throw Error('Expected width from 1% to 100%');
          width = Number(value.slice(0,-1));
        } else if (key === 'crop') {
          const parts = value.split(',').map(s => s.trim());
          if (parts.length !== 4 || parts.some(s => !/^\d+$/.test(s) || Number(s) > 8192))
            throw Error('Expected crop=x,y,width,height in source pixels');
          crop = parts.map(Number);
          if (!crop[2] || !crop[3]) throw Error('Crop dimensions must be positive');
        } else {
          if (value !== 'top' && value !== 'bottom')
            throw Error('Expected caption=top or caption=bottom');
          top = value === 'top';
        }
      }
      return [node.image(path, caption(reference,title), {width,crop,top})];
    }
  };

  return {figure};
});
