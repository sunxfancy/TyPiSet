const months = ['sausio','vasario','kovo','balandžio','gegužės','birželio','liepos','rugpjūčio','rugsėjo','spalio','lapkričio','gruodžio'];

export const locales = {'lt': {
  Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Paveikslas', Table: 'Lentelė',
  References: 'Literatūra', Proof: 'Įrodymas'
}};

export const localeOptions = {'lt': {
  aliases: ['lt-lt', 'lithuanian'],
  formatDate: (y, month, day) => y + ' m. ' + months[month - 1] + ' ' + day + ' d.'
}};
