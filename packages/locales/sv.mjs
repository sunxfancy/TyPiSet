const months = ['januari','februari','mars','april','maj','juni','juli','augusti','september','oktober','november','december'];

export const locales = {'sv': {
  Theorem: 'Sats', Lemma: 'Lemma', Figure: 'Figur', Table: 'Tabell',
  References: 'Referenser', Proof: 'Bevis'
}};

export const localeOptions = {'sv': {
  aliases: ['sv-se', 'swedish'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
