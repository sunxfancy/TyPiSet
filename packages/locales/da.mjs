const months = ['januar','februar','marts','april','maj','juni','juli','august','september','oktober','november','december'];

export const locales = {'da': {
  Theorem: 'Sætning', Lemma: 'Lemma', Figure: 'Figur', Table: 'Tabel',
  References: 'Referencer', Proof: 'Bevis'
}};

export const localeOptions = {'da': {
  aliases: ['da-dk', 'danish'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
