const months = ['janeiro','fevereiro','março','abril','maio','junho','julho','agosto','setembro','outubro','novembro','dezembro'];

export const locales = {'pt': {
  Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Figura', Table: 'Tabela',
  References: 'Referências', Proof: 'Demonstração'
}};

export const localeOptions = {'pt': {
  aliases: ['pt-br', 'pt-pt', 'portuguese'],
  formatDate: (y, month, day) => day + ' de ' + months[month - 1] + ' de ' + y
}};
