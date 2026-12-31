const months = ['januar','februar','mars','april','mai','juni','juli','august','september','oktober','november','desember'];

export const locales = {'nb': {
  Theorem: 'Teorem', Lemma: 'Lemma', Figure: 'Figur', Table: 'Tabell',
  References: 'Referanser', Proof: 'Bevis'
}};

export const localeOptions = {'nb': {
  aliases: ['no', 'nb-no', 'norwegian', 'norsk'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
