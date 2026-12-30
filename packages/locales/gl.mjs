const months = ['xaneiro','febreiro','marzo','abril','maio','xuño','xullo','agosto','setembro','outubro','novembro','decembro'];

export const locales = {'gl': {
  Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Figura', Table: 'Táboa',
  References: 'Referencias', Proof: 'Demostración'
}};

export const localeOptions = {'gl': {
  aliases: ['gl-es', 'galician'],
  formatDate: (y, month, day) => day + ' de ' + months[month - 1] + ' de ' + y
}};
