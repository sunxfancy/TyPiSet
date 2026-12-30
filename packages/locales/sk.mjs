const months = ['januára','februára','marca','apríla','mája','júna','júla','augusta','septembra','októbra','novembra','decembra'];

export const locales = {'sk': {
  Theorem: 'Veta', Lemma: 'Lema', Figure: 'Obrázok', Table: 'Tabuľka',
  References: 'Literatúra', Proof: 'Dôkaz'
}};

export const localeOptions = {'sk': {
  aliases: ['sk-sk', 'slovak'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
