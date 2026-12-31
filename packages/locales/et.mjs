const months = ['jaanuar','veebruar','märts','aprill','mai','juuni','juuli','august','september','oktoober','november','detsember'];

export const locales = {'et': {
  Theorem: 'Teoreem', Lemma: 'Lemma', Figure: 'Joonis', Table: 'Tabel',
  References: 'Kirjandus', Proof: 'Tõestus'
}};

export const localeOptions = {'et': {
  aliases: ['et-ee', 'estonian'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
