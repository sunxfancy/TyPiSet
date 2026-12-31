const months = ['January','February','March','April','May','June','July','August','September','October','November','December'];

export const locales = {'en': {
  Theorem: 'Theorem', Lemma: 'Lemma', Corollary: 'Corollary', Proposition: 'Proposition',
  Assumption: 'Assumption', Definition: 'Definition', Example: 'Example', Remark: 'Remark',
  Proof: 'Proof', Algorithm: 'Algorithm', Table: 'Table', Figure: 'Figure', System: 'System',
  Chart: 'Chart', Plot: 'Plot', Measurement: 'Measurement', Conversion: 'Conversion',
  Reaction: 'Reaction', Flow: 'Flow', Listing: 'Listing', Schedule: 'Schedule',
  Timing: 'Timing', Sequence: 'Sequence', Circuit: 'Circuit', Sample: 'Sample',
  Input: 'Input: ', Output: 'Output: ', Equation: 'Equation ', Section: 'Section',
  Mean: 'Mean', SampleSD: 'Sample SD', Median: 'Median', Range: 'Range', to: ' to ',
  and: ' and ', etAl: ' et al.', listAnd: ', and ', page: 'page ', pages: 'pages ',
  cited: 'cited on ', References: 'References',
  sectionName: 'section', subsectionName: 'subsection'
}};

export const localeOptions = {'en': {
  aliases: ['en-us', 'english', 'american'],
  abbreviations: {Theorem:'Thm.', Lemma:'Lem.', Corollary:'Cor.', Proposition:'Prop.', Assumption:'Assum.',
       Definition:'Def.', Example:'Ex.', Remark:'Rem.', Proof:'Pf.', Algorithm:'Alg.', Table:'Tab.',
       Figure:'Fig.', Equation:'Eq.', Section:'Sec.', Chapter:'Chap.', Claim:'Cl.', Step:'Step'},
  formatDate: (y, month, day) => months[month - 1] + ' ' + day + ', ' + y,
  heading: (ref, title) => ref + '. ' + title,
  academicHeading: (ref, title) => ref + (title ? ' (' + title + ')' : '') + '.',
  pluralize(name) {
    if (/sis$/.test(name)) return name.slice(0, -2) + 'es';
    if (/[^aeiou]y$/i.test(name)) return name.slice(0, -1) + 'ies';
    return name + (/(s|x|z|ch|sh)$/i.test(name) ? 'es' : 's');
  },
  stepReference: (ref, step) => ref + ', line ' + step
}};
