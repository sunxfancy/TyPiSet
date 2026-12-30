import {heading} from './i18n.mjs';

// Count atoms and net charge independently. A charge follows the formula before its phase.
const elements = new Set(('H He Li Be B C N O F Ne Na Mg Al Si P S Cl Ar K Ca Sc Ti V Cr Mn Fe Co Ni Cu Zn Ga Ge As Se Br Kr Rb Sr Y Zr Nb Mo Tc Ru Rh Pd Ag Cd In Sn Sb Te I Xe Cs Ba La Ce Pr Nd Pm Sm Eu Gd Tb Dy Ho Er Tm Yb Lu Hf Ta W Re Os Ir Pt Au Hg Tl Pb Bi Po At Rn Fr Ra Ac Th Pa U Np Pu Am Cm Bk Cf Es Fm Md No Lr Rf Db Sg Bh Hs Mt Ds Rg Cn Nh Fl Mc Lv Ts Og').split(' '));

function add(counts, symbol, number) {
  const total = (counts.get(symbol) || 0) + number;
  if (!Number.isSafeInteger(total)) throw Error('Atom count exceeds integer precision');
  counts.set(symbol, total);
}

function molecule(input, totals) {
  input = input.replace(/^(\d*\s*)e-$/, '$1e^-');
  const phase = /\((aq|l|s|g)\)$/.exec(input);
  const species = phase ? input.slice(0, phase.index) : input;
  const suffix = /\^(\d*)([+-])$/.exec(species);
  const charged = suffix ? species.slice(0, suffix.index) : species;
  if (suffix && (suffix[1].startsWith('0') || suffix[1].length > 6))
    throw Error('Invalid charge in '+input);
  // Hydrates use mhchem's * or . separator. The water unit is counted with the salt.
  const hydrate = /(?:\*|·|\.)(\d*)H2O$/.exec(charged);
  const formula = hydrate ? charged.slice(0, hydrate.index) : charged;
  if (formula.includes('^') && !/\^(?:\{\d{1,3}\}|\d{1,3})(?:_(?:\{\d{1,3}\}|\d{1,3}))?/.test(formula))
    throw Error('Invalid isotope in '+input);
  const charge = suffix ? Number(suffix[1] || 1) * (suffix[2] === '+' ? 1 : -1) : 0;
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
  function isotope() {
    if (formula[pos] !== '^') return {mass:'', atomic:''};
    pos++;
    const mass = take(/^\{(\d{1,3})\}/) || take(/^\d{1,3}/);
    if (!mass) throw Error('Invalid isotope in '+input);
    let atomic = '';
    if (formula[pos] === '_') {
      pos++;
      atomic = take(/^\{(\d{1,3})\}/) || take(/^\d{1,3}/);
      if (!atomic) throw Error('Invalid isotope in '+input);
    }
    return {mass: mass.replace(/[{}]/g, ''), atomic: atomic.replace(/[{}]/g, '')};
  }
  function group(depth) {
    if (depth > 12) throw Error('Too many nested groups');
    const atoms = new Map();
    let tex = '';
    while (pos < formula.length && formula[pos] !== ')') {
      let part, prefix = '';
      const marks = isotope();
      if (take(/^\(/)) {
        if (marks.mass) throw Error('Isotope markers belong to a nuclide');
        const nested = group(depth + 1);
        if (!take(/^\)/)) throw Error('Unclosed group in '+input);
        part = nested.atoms;
        tex += '(' + nested.tex + ')';
      } else {
        const nucleon = take(/^[np](?![a-z])/);
        const symbol = nucleon || take(/^[A-Z][a-z]?/);
        if (!nucleon && !elements.has(symbol))
          throw Error('Invalid element at '+formula.slice(pos-symbol.length));
        if (marks.mass && marks.mass.startsWith('0') && marks.mass !== '0')
          throw Error('Invalid isotope in '+input);
        part = new Map([[symbol, 1]]);
        const body = nucleon ? '\\mathrm{' + symbol + '}' : '\\mathrm{' + symbol + '}';
        prefix = marks.mass
          ? '^{' + marks.mass + '}' + (marks.atomic ? '_{' + marks.atomic + '}' : '')
          : '';
        tex += prefix + body;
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
  if (charge) add(totals,'charge',k*charge);
  const coefficient = k===1 ? '' : String(k);
  if (formula.slice(pos)==='e') {
    if (charge!==-1 || phase || hydrate) throw Error('Expected e^- without a phase');
    return coefficient+'\\mathrm{e}^{-}';
  }
  const parsed = group(0);
  if (pos !== formula.length) throw Error('Unexpected closing group in '+input);
  for (const [symbol,n] of parsed.atoms) add(totals,symbol,k*n);
  let water = '';
  if (hydrate) {
    const n = Number(hydrate[1] || 1);
    if (hydrate[1] && (hydrate[1].startsWith('0') || hydrate[1].length > 3))
      throw Error('Invalid hydrate in '+input);
    add(totals, 'H', k*n*2);
    add(totals, 'O', k*n);
    water = '\\cdot ' + (n===1 ? '' : n) + '\\mathrm{H_2O}';
  }
  const superscript = suffix ? '^{'+(Math.abs(charge)===1?'':suffix[1])+suffix[2]+'}' : '';
  return coefficient + parsed.tex + water + superscript + (phase?'(\\mathrm{'+phase[1]+'})':'');
}

// A '+' belonging to a charge is not a separator, even in compact input.
function reactionSide(text, totals) {
  const terms = [];
  let start = 0;
  for (const match of text.matchAll(/\^\d*[+-]|\+/g)) {
    if (match[0] !== '+') continue;
    terms.push(molecule(text.slice(start, match.index).trim(), totals));
    start = match.index+1;
  }
  terms.push(molecule(text.slice(start).trim(), totals));
  return terms.join('+');
}

function reactionArrow(arrow, label) {
  const forward = arrow==='->';
  if (label===undefined) return forward ? '\\rightarrow ' : '\\leftrightarrow ';
  label = label.trim();
  if (!/^[A-Za-z0-9 .,+():/-]{1,48}$/.test(label))
    throw Error('Expected a short plain-text reaction condition');
  const condition = '\\mathrm{'+label.replace(/\s+/g,'\\,')+'}';
  return forward ? '\\xrightarrow{'+condition+'}' :
    '\\overset{'+condition+'}{\\longleftrightarrow}';
}

export default {
  reaction: {
    label:'Reaction', counter:'reaction',
    document:true,
    parse({title,body,reference,form,locale},node) {
      const rows = form==='line' ? [title] : body.trim().split(/\n+/);
      const out = [node.heading(heading(locale, reference, body ? title : ''))];
      for (const row of rows) {
        if (row.length>2048) throw Error('Reaction too long');
        const sides = row.split(/(<->|->)/);
        if (sides.length!==3) throw Error('Expected reactants -> products');
        const left = new Map(), right = new Map();
        const condition = /^\s*\[([^\]]*)\]/.exec(sides[2]);
        const arrow = reactionArrow(sides[1],condition?.[1]);
        const a = reactionSide(sides[0],left);
        const b = reactionSide(sides[2].slice(condition?.[0].length || 0),right);
        for (const symbol of new Set([...left.keys(),...right.keys()])) {
          const l=left.get(symbol)||0, r=right.get(symbol)||0;
          if (l!==r) throw Error('Unbalanced '+symbol+': '+l+' vs '+r+' in '+row);
        }
        out.push(node.equation(a+arrow+b));
      }
      return out;
    }
  }
};
