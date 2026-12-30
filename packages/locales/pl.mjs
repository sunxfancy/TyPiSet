const months = ['stycznia','lutego','marca','kwietnia','maja','czerwca','lipca','sierpnia','września','października','listopada','grudnia'];

export const locales = {'pl': {
  Theorem: 'Twierdzenie', Lemma: 'Lemat', Figure: 'Rysunek', Table: 'Tabela',
  References: 'Literatura', Proof: 'Dowód'
}};

export const localeOptions = {'pl': {
  aliases: ['pl-pl', 'polish'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
