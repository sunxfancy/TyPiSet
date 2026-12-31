const months = ['január','február','március','április','május','június','július','augusztus','szeptember','október','november','december'];

export const locales = {'hu': {
  Theorem: 'Tétel', Lemma: 'Lemma', Figure: 'Ábra', Table: 'Táblázat',
  References: 'Hivatkozások', Proof: 'Bizonyítás'
}};

export const localeOptions = {'hu': {
  aliases: ['hu-hu', 'hungarian', 'magyar'],
  formatDate: (y, month, day) => y + '. ' + months[month - 1] + ' ' + day + '.'
}};
