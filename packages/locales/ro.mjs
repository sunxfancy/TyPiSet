const months = ['ianuarie','februarie','martie','aprilie','mai','iunie','iulie','august','septembrie','octombrie','noiembrie','decembrie'];

export const locales = {'ro': {
  Theorem: 'Teoremă', Lemma: 'Lemă', Figure: 'Figura', Table: 'Tabel',
  References: 'Referințe', Proof: 'Demonstrație'
}};

export const localeOptions = {'ro': {
  aliases: ['ro-ro', 'romanian'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
