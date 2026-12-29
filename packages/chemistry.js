// A neutral chemical formula is a sequence of atoms and parenthesized groups.
const elements = new Set(('H He Li Be B C N O F Ne Na Mg Al Si P S Cl Ar K Ca Sc Ti V Cr Mn Fe Co Ni Cu Zn Ga Ge As Se Br Kr Rb Sr Y Zr Nb Mo Tc Ru Rh Pd Ag Cd In Sn Sb Te I Xe Cs Ba La Ce Pr Nd Pm Sm Eu Gd Tb Dy Ho Er Tm Yb Lu Hf Ta W Re Os Ir Pt Au Hg Tl Pb Bi Po At Rn Fr Ra Ac Th Pa U Np Pu Am Cm Bk Cf Es Fm Md No Lr Rf Db Sg Bh Hs Mt Ds Rg Cn Nh Fl Mc Lv Ts Og').split(' '));

function add(counts, symbol, number) {
  const total = (counts.get(symbol) || 0) + number;
  if (!Number.isSafeInteger(total)) throw Error('Atom count exceeds integer precision');
  counts.set(symbol, total);
}

function molecule(input, totals) {
  const phase = /\((aq|l|s|g)\)$/.exec(input);
  const formula = phase ? input.slice(0, phase.index) : input;
  let pos = 0;
  function take(pattern) {
    const token = pattern.exec(formula.slice(pos))?.[0] || '';
    pos += token.length;
    return token;
  }
  function count() {
    const digits = take(/^\d+/);
    if (digits.startsWith('0') || digits.length > 6) throw Error('Invalid multiplier in '+input);
    return Number(digits || 1);
  }
  function group(depth) {
    if (depth > 12) throw Error('Too many nested groups');
    const atoms = new Map();
    let tex = '';
    while (pos < formula.length && formula[pos] !== ')') {
      let part;
      if (take(/^\(/)) {
        const nested = group(depth + 1);
        if (!take(/^\)/)) throw Error('Unclosed group in '+input);
        part = nested.atoms;
        tex += '(' + nested.tex + ')';
      } else {
        const symbol = take(/^[A-Z][a-z]?/);
        if (!elements.has(symbol)) throw Error('Invalid element at '+formula.slice(pos-symbol.length));
        part = new Map([[symbol,1]]);
        tex += '\\mathrm{' + symbol + '}';
      }
      const n = count();
      if (n > 1) tex += '_{' + n + '}';
      for (const [key,value] of part) add(atoms,key,n*value);
    }
    if (!atoms.size) throw Error('Expected a molecular formula');
    return {atoms,tex};
  }
  const k = count();
  take(/^\s*/);
  const parsed = group(0);
  if (pos !== formula.length) throw Error('Unexpected closing group in '+input);
  for (const [symbol,n] of parsed.atoms) add(totals,symbol,k*n);
  return (k===1?'':String(k)) + parsed.tex + (phase?'(\\mathrm{'+phase[1]+'})':'');
}

typiset.module('chemistry', () => ( {
  reaction: {
    label:'Reaction', counter:'reaction',
    document:true,
    parse({title,body,reference,form},node) {
      const rows = form==='line' ? [title] : body.trim().split(/\n+/);
      const out = [node.heading(reference + (body && title ? '. '+title : ''))];
      for (const row of rows) {
        if (row.length>2048) throw Error('Reaction too long');
        const sides = row.split(/(<->|->)/);
        if (sides.length!==3) throw Error('Expected reactants -> products');
        const left = new Map(), right = new Map();
        const side = (s,totals) => s.split('+').map(x=>molecule(x.trim(),totals)).join('+');
        const a=side(sides[0],left), b=side(sides[2],right);
        for (const symbol of new Set([...left.keys(),...right.keys()])) {
          const l=left.get(symbol)||0, r=right.get(symbol)||0;
          if (l!==r) throw Error('Unbalanced '+symbol+': '+l+' vs '+r+' in '+row);
        }
        out.push(node.equation(a+(sides[1]==='->'?'\\rightarrow ':'\\leftrightarrow ')+b));
      }
      return out;
    }
  }
}));
