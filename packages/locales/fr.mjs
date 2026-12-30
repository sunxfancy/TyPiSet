const months = ['janvier','février','mars','avril','mai','juin','juillet','août','septembre','octobre','novembre','décembre'];

export const locales = {'fr': {
  Theorem: 'Théorème', Lemma: 'Lemme', Corollary: 'Corollaire', Proposition: 'Proposition',
  Assumption: 'Hypothèse', Definition: 'Définition', Example: 'Exemple', Remark: 'Remarque',
  Proof: 'Preuve', Algorithm: 'Algorithme', Table: 'Table', Figure: 'Figure', System: 'Système',
  Chart: 'Graphique', Plot: 'Courbe', Measurement: 'Mesure', Conversion: 'Conversion',
  Reaction: 'Réaction', Flow: 'Flux', Listing: 'Listing', Schedule: 'Planning',
  Timing: 'Chronogramme', Sequence: 'Séquence', Circuit: 'Circuit', Sample: 'Échantillon',
  Input: 'Entrée : ', Output: 'Sortie : ', Equation: 'Équation ', Section: 'section',
  Mean: 'Moyenne', SampleSD: 'Écart-type', Median: 'Médiane', Range: 'Étendue', to: ' à ',
  and: ' et ', etAl: ' et al.', listAnd: ' et ', page: 'p. ', pages: 'pp. ',
  cited: 'cité p. ', References: 'Références',
  sectionName: 'section', subsectionName: 'sous-section'
}};

export const localeOptions = {'fr': {
  aliases: ['fr-fr', 'french', 'francais'],
  abbreviations: {Theorem:'théor.', Lemma:'lemme', Corollary:'cor.', Proposition:'prop.', Assumption:'hyp.',
       Definition:'déf.', Example:'ex.', Remark:'rem.', Proof:'dém.', Algorithm:'alg.', Table:'tab.',
       Figure:'fig.', Equation:'éq.', Section:'sect.', Chapter:'chap.', Claim:'aff.', Step:'étape'},
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y,
  pluralize: name => /[sx]$/i.test(name) ? name : name + 's',
  stepReference: (ref, step) => ref + ', ligne ' + step
}};
