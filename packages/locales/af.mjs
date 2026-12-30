const months = ['Januarie','Februarie','Maart','April','Mei','Junie','Julie','Augustus','September','Oktober','November','Desember'];

export const locales = {'af': {
  Theorem: 'Stelling', Lemma: 'Lemma', Figure: 'Figuur', Table: 'Tabel',
  References: 'Verwysings', Proof: 'Bewys'
}};

export const localeOptions = {'af': {
  aliases: ['af-za', 'afrikaans'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
