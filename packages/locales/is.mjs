const months = ['janúar','febrúar','mars','apríl','maí','júní','júlí','ágúst','september','október','nóvember','desember'];

export const locales = {'is': {
  Theorem: 'Setning', Lemma: 'Lemma', Figure: 'Mynd', Table: 'Tafla',
  References: 'Heimildir', Proof: 'Sönnun'
}};

export const localeOptions = {'is': {
  aliases: ['is-is', 'icelandic'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
