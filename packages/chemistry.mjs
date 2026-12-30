import {heading} from './i18n.mjs';

// Count atoms and net charge independently. A charge follows the formula before its phase.
const elements = new Set(('H He Li Be B C N O F Ne Na Mg Al Si P S Cl Ar K Ca Sc Ti V Cr Mn Fe Co Ni Cu Zn Ga Ge As Se Br Kr Rb Sr Y Zr Nb Mo Tc Ru Rh Pd Ag Cd In Sn Sb Te I Xe Cs Ba La Ce Pr Nd Pm Sm Eu Gd Tb Dy Ho Er Tm Yb Lu Hf Ta W Re Os Ir Pt Au Hg Tl Pb Bi Po At Rn Fr Ra Ac Th Pa U Np Pu Am Cm Bk Cf Es Fm Md No Lr Rf Db Sg Bh Hs Mt Ds Rg Cn Nh Fl Mc Lv Ts Og').split(' '));
const greek = {
  alpha:'\\alpha', beta:'\\beta', gamma:'\\gamma', delta:'\\delta', epsilon:'\\epsilon',
  zeta:'\\zeta', eta:'\\eta', theta:'\\theta', iota:'\\iota', kappa:'\\kappa',
  lambda:'\\lambda', mu:'\\mu', nu:'\\nu', xi:'\\xi', pi:'\\pi', rho:'\\rho',
  sigma:'\\sigma', tau:'\\tau', upsilon:'\\upsilon', phi:'\\phi', chi:'\\chi',
  psi:'\\psi', omega:'\\omega'
};
const arrows = [
  ['<=>>', '\\overset{\\rightharpoonup}{\\longrightarrow}'],
  ['<<=>', '\\overset{\\leftharpoonup}{\\longleftarrow}'],
  ['<=>', '\\rightleftharpoons'],
  ['<-->', '\\longleftrightarrow'],
  ['<->', '\\leftrightarrow'],
  ['<-', '\\leftarrow'],
  ['->', '\\rightarrow']
];
const roman = /^(?:I|II|III|IV|V|VI|VII|VIII|IX|X)$/;

function add(counts, symbol, number) {
  const total = (counts.get(symbol) || 0) + number;
  if (!Number.isFinite(total)) throw Error('Atom count exceeds integer precision');
  counts.set(symbol, total);
}

function nearly(a, b) {
  return Math.abs(a - b) < 1e-9;
}

function molecule(input, totals) {
  input = input.replace(/^(\d*\s*)e-$/, '$1e^-');
  let mark = '';
  if (/\s+\(?v\)?$/.test(input)) {
    mark = '\\downarrow ';
    input = input.replace(/\s+\(?v\)?$/, '');
  } else if (/\s+\(?\^\)?$/.test(input)) {
    mark = '\\uparrow ';
    input = input.replace(/\s+\(?\^\)?$/, '');
  }
  input = input.replace(/\\\{/g, '{').replace(/\\\}/g, '}');
  const phase = /\((aq|l|s|g)\)$/.exec(input);
  let species = phase ? input.slice(0, phase.index) : input;
  species = species.replace(/^([A-Z][a-z]?)\s+([IVX]{1,6})\s*$/, '$1^{$2}');
  const oxidation = /\^(?:\{([IVX]{1,6})\}|([IVX]{1,6}))$/.exec(species);
  const oxidized = oxidation ? species.slice(0, oxidation.index) : species;
  const radical = /\^(?:\{([^}]*\.[^}]*)\}|\.)$/.exec(oxidized);
  const rooted = radical ? oxidized.slice(0, radical.index) : oxidized;
  const suffix = /\^(\d*)([+-])$/.exec(rooted) || /(?<=[A-Za-z0-9\]\)])(\d*)([+-])$/.exec(rooted);
  const charged = suffix ? rooted.slice(0, suffix.index) : rooted;
  if (suffix && (suffix[1].startsWith('0') || suffix[1].length > 6))
    throw Error('Invalid charge in '+input);
  // Hydrates use mhchem's * or . separator. A leading 0.5 is a coefficient, not a hydrate.
  const decimalLead = /^\d+\.\d+/.exec(charged);
  const hydrateSource = decimalLead ? charged.slice(decimalLead[0].length) : charged;
  const hydrateMatch = /(?:\*|·|\.)\s*(\d*)\s*H2O$/.exec(hydrateSource);
  const hydrate = hydrateMatch;
  const formula = hydrate
    ? charged.slice(0, (decimalLead ? decimalLead[0].length : 0) + hydrateMatch.index)
    : charged;
  if (formula.includes('^') &&
      !/\^(?:\{\d{1,3}\}|\d{1,3}|\{[IVX]{1,6}\}|[IVX]{1,6}|\{[^}]{0,8}\}|\.)/.test(formula))
    throw Error('Invalid isotope in '+input);
  const charge = suffix ? Number(suffix[1] || 1) * (suffix[2] === '+' ? 1 : -1) : 0;
  let pos = 0, loose = Boolean(oxidation || radical || /[_\\{}[\]=#-]/.test(formula));
  function take(pattern) {
    const token = pattern.exec(formula.slice(pos))?.[0] || '';
    pos += token.length;
    return token;
  }
  function count() {
    const wrapped = take(/^\((\d+)\/(\d+)\)/);
    const fraction = wrapped || take(/^(\d+)\/(\d+)/);
    if (fraction) {
      loose = true;
      const [, num, den] = /^\(?(\d+)\/(\d+)\)?$/.exec(fraction);
      if (den === '0' || num.startsWith('0') || den.startsWith('0')) throw Error('Invalid multiplier in '+input);
      return Number(num) / Number(den);
    }
    const decimal = take(/^\d+\.\d+/);
    if (decimal) {
      loose = true;
      return Number(decimal);
    }
    const digits = take(/^\d+/);
    if (!digits) return 1;
    if (digits.startsWith('0') || digits.length > 6) throw Error('Invalid multiplier in '+input);
    return Number(digits);
  }
  function isotope() {
    if (formula[pos] !== '^') return {mass:'', atomic:''};
    if (/^\^(?:\{[IVX]{1,6}\}|[IVX]{1,6}|\{[^}]*\.[^}]*\}|\.)/.test(formula.slice(pos)))
      return {mass:'', atomic:''};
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
  function subscript() {
    if (formula[pos] !== '_') return '';
    pos++;
        const variable = take(/^\{([A-Za-z0-9+\-]{1,12})\}/) || take(/^[A-Za-z]/) || take(/^\d+/);
    if (!variable) throw Error('Invalid subscript in '+input);
    loose = true;
    return variable.replace(/[{}]/g, '');
  }
  function group(depth, closer) {
    if (depth > 12) throw Error('Too many nested groups');
    const atoms = new Map();
    let tex = '';
    while (pos < formula.length && formula[pos] !== closer && !(closer === ')' && formula[pos] === ']')) {
      let part, prefix = '';
      const namedBond = take(/^\\bond\{([^{}]{1,8})\}/);
      if (namedBond) {
        const kind = /^\\bond\{([^{}]{1,8})\}$/.exec(namedBond)[1];
        tex += kind === '#' || kind === '3' ? '\\equiv ' : kind === '=' || kind === '2' ? '=' :
          kind === '1' || kind === '-' ? '\\text{-}' : kind === '...' ? '\\cdots ' : '-';
        loose = true;
        continue;
      }
      if (take(/^\\/)) {
        const name = take(/^[A-Za-z]+/);
        if (!greek[name]) throw Error('Unknown greek letter '+name);
        loose = true;
        part = new Map();
        tex += '\\mathrm{' + greek[name] + '}';
        const n = count();
        if (n > 1) tex += '_{' + n + '}';
        continue;
      }
      const bond = take(/^[=#-]/);
      if (bond) {
        tex += bond === '#' ? '\\equiv ' : bond;
        continue;
      }
      const marks = isotope();
      const open = take(/^[({\[]/);
      if (open) {
        if (marks.mass) throw Error('Isotope markers belong to a nuclide');
        const closer = open === '(' ? ')' : open === '{' ? '}' : ']';
        const nested = group(depth + 1, closer);
        const close = take(open === '(' ? /^\)/ : open === '{' ? /^\}/ : /^\]/);
        if (!close) throw Error('Unclosed group in '+input);
        part = nested.atoms;
        const left = open === '{' ? '\\{' : open;
        const right = close === '}' ? '\\}' : close;
        tex += left + nested.tex + right;
      } else {
        const nucleon = take(/^[np](?![a-z])/);
        const symbol = nucleon || take(/^[A-Z][a-z]?/);
        if (!nucleon && !elements.has(symbol))
          throw Error('Invalid element at '+formula.slice(pos-symbol.length));
        if (marks.mass && marks.mass.startsWith('0') && marks.mass !== '0')
          throw Error('Invalid isotope in '+input);
        part = new Map([[symbol, 1]]);
        const body = '\\mathrm{' + symbol + '}';
        prefix = marks.mass
          ? '^{' + marks.mass + '}' + (marks.atomic ? '_{' + marks.atomic + '}' : '')
          : '';
        tex += prefix + body;
        const variable = subscript();
        if (variable) {
          const italic = /^[A-Za-z]+$/.test(variable);
          tex += '_{' + (italic ? '\\mathit{' + variable + '}' : variable) + '}';
          part = new Map();
        }
        if (formula[pos] === '^') {
          const ox = /^\^(?:\{([IVX]{1,6})\}|([IVX]{1,6}))/.exec(formula.slice(pos));
          if (ox && roman.test(ox[1] || ox[2])) {
            pos += ox[0].length;
            tex += '^{\\mathrm{' + (ox[1] || ox[2]) + '}}';
            loose = true;
          }
        }
      }
      const n = count();
      if (n > 1) tex += '_{' + n + '}';
      if (n !== 1 && !Number.isInteger(n)) loose = true;
      for (const [key,value] of part) add(atoms,key,n*value);
    }
    if (!atoms.size && !loose) throw Error('Expected a molecular formula');
    if (!tex) throw Error('Expected a molecular formula');
    return {atoms,tex};
  }
  const k = count();
  take(/^\s*/);
  if (charge) add(totals,'charge',k*charge);
  if (radical && /-$/.test(radical[1] || '')) add(totals,'charge',-k);
  if (radical && /\+$/.test(radical[1] || '')) add(totals,'charge',k);
  if (formula.slice(pos)==='e') {
    if (charge!==-1 || phase || hydrate) throw Error('Expected e^- without a phase');
    const electron = k===1 ? '' : String(k);
    return electron+'\\mathrm{e}^{-}';
  }
  const parsed = group(0, '');
  if (pos !== formula.length) throw Error('Unexpected closing group in '+input);
  if (!loose) for (const [symbol,n] of parsed.atoms) add(totals,symbol,k*n);
  else totals.set('loose', 1);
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
  const ox = oxidation ? '^{\\mathrm{' + (oxidation[1] || oxidation[2]) + '}}' : '';
  const radicalBody = radical ? (radical[1] || '.') : '';
  const radicalCharge = /([+-])$/.exec(radicalBody);
  const dots = (radicalBody.match(/\./g) || []).length;
  const countDots = /^(\d+)\./.exec(radicalBody);
  const rad = radical
    ? '^{' + (countDots ? countDots[1] : '') + (dots > 1 ? '\\bullet\\bullet' : '\\bullet') +
      (radicalCharge ? radicalCharge[1] : '') + '}'
    : '';
  let coeff = '';
  if (k !== 1) {
    const lead = /^(\(\d+\/\d+\)|\d+\/\d+)\s*/.exec(charged.trim());
    if (lead) {
      const frac = /(\d+)\/(\d+)/.exec(lead[1]);
      coeff = frac ? '\\frac{' + frac[1] + '}{' + frac[2] + '}' : String(k);
    } else if (Number.isInteger(k)) coeff = String(k);
    else coeff = String(k);
  }
  return coeff + parsed.tex + water + ox + rad + superscript + (phase?'(\\mathrm{'+phase[1]+'})':'') + (mark ? '\\,' + mark.trim() : '');
}

// A '+' belonging to a charge is not a separator, even in compact input.
function reactionSide(text, totals) {
  const terms = [];
  let start = 0, depth = 0;
  for (let i = 0; i < text.length; i++) {
    if (text[i] === '{' || text[i] === '(' || text[i] === '[') depth++;
    if (text[i] === '}' || text[i] === ')' || text[i] === ']') depth = Math.max(0, depth - 1);
    if (text[i] !== '+' || depth) continue;
    let j = i - 1;
    while (j >= 0 && /\d/.test(text[j])) j--;
    const caretCharge = j >= 0 && text[j] === '^';
    const before = text[i - 1] || '';
    const after = text[i + 1] || '';
    const bareCharge = /[A-Za-z\]\)]/.test(before) && (after === '' || /\s/.test(after) || after === '(');
    if (caretCharge || bareCharge) continue;
    terms.push(molecule(text.slice(start, i).trim(), totals));
    start = i + 1;
  }
  terms.push(molecule(text.slice(start).trim(), totals));
  return terms.join('+');
}

function reactionArrow(arrow, above, below) {
  const found = arrows.find(([token]) => token === arrow);
  const command = found ? found[1] : '\\rightarrow ';
  if (above === undefined && below === undefined) return command.endsWith(' ') ? command : command + ' ';
  const clean = label => {
    label = label.trim();
    if (!/^[A-Za-z0-9 .,+():/-]{1,48}$/.test(label))
      throw Error('Expected a short plain-text reaction condition');
    return '\\mathrm{'+label.replace(/\s+/g,'\\,')+'}';
  };
  if (below === undefined) {
    if (arrow === '->') return '\\xrightarrow{'+clean(above)+'}';
    if (arrow === '<->') return '\\overset{'+clean(above)+'}{\\longleftrightarrow}';
    return '\\overset{'+clean(above)+'}{'+command+'}';
  }
  return '\\xrightarrow['+clean(below)+']{'+clean(above || '')+'}';
}

function splitReaction(row) {
  for (const [token] of arrows) {
    const at = row.indexOf(token);
    if (at > 0) return [row.slice(0, at), token, row.slice(at + token.length)];
  }
  return null;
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
        const sides = splitReaction(row);
        if (!sides) throw Error('Expected reactants -> products');
        const left = new Map(), right = new Map();
        const condition = /^\s*\[([A-Za-z][^\[\]()]{0,47})\](?:\[([^\[\]()]{0,48})\])?(?=\s|$)/.exec(sides[2]);
        const arrow = reactionArrow(sides[1], condition?.[1], condition?.[2]);
        const a = reactionSide(sides[0], left);
        const b = reactionSide(sides[2].slice(condition?.[0].length || 0), right);
        if (!left.has('loose') && !right.has('loose')) {
          for (const symbol of new Set([...left.keys(),...right.keys()])) {
            const l=left.get(symbol)||0, r=right.get(symbol)||0;
            if (!nearly(l, r)) throw Error('Unbalanced '+symbol+': '+l+' vs '+r+' in '+row);
          }
        }
        out.push(node.equation(a+arrow+b));
      }
      return out;
    }
  },
  ce: {
    label:'Formula', counter:false,
    parse({title, body, form}, node) {
      const totals = new Map();
      const source = (form === 'line' ? title : (body || title)).trim();
      return [node.equation(molecule(source, totals))];
    }
  }
};
