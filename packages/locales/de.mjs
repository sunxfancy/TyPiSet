const months = ['Januar','Februar','März','April','Mai','Juni','Juli','August','September','Oktober','November','Dezember'];

export const locales = {'de': {
  Theorem: 'Satz', Lemma: 'Lemma', Corollary: 'Korollar', Proposition: 'Proposition',
  Assumption: 'Annahme', Definition: 'Definition', Example: 'Beispiel', Remark: 'Bemerkung',
  Proof: 'Beweis', Algorithm: 'Algorithmus', Table: 'Tabelle', Figure: 'Abbildung', System: 'System',
  Chart: 'Diagramm', Plot: 'Graph', Measurement: 'Messung', Conversion: 'Umrechnung',
  Reaction: 'Reaktion', Flow: 'Ablauf', Listing: 'Listing', Schedule: 'Plan',
  Timing: 'Zeitablauf', Sequence: 'Sequenz', Circuit: 'Schaltung', Sample: 'Stichprobe',
  Input: 'Eingabe: ', Output: 'Ausgabe: ', Equation: 'Gleichung ', Section: 'Abschnitt',
  Mean: 'Mittelwert', SampleSD: 'Stichproben-SA', Median: 'Median', Range: 'Spanne', to: ' bis ',
  and: ' und ', etAl: ' et al.', listAnd: ' und ', page: 'Seite ', pages: 'Seiten ',
  cited: 'zitiert auf S. ', References: 'Literatur'
}};

export const localeOptions = {'de': {
  aliases: ['de-de', 'german', 'ngerman'],
  abbreviations: {Theorem:'Satz', Lemma:'Lem.', Corollary:'Kor.', Proposition:'Prop.', Assumption:'Ann.',
       Definition:'Def.', Example:'Bsp.', Remark:'Bem.', Proof:'Bew.', Algorithm:'Alg.', Table:'Tab.',
       Figure:'Abb.', Equation:'Gl.', Section:'Abschn.', Chapter:'Kap.', Claim:'Beh.', Step:'Schritt'},
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y,
  pluralize: name => name,
  stepReference: (ref, step) => ref + ', Zeile ' + step
}};
