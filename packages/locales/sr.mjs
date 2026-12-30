const months = ['јануар','фебруар','март','април','мај','јун','јул','август','септембар','октобар','новембар','децембар'];

export const locales = {'sr': {
  Theorem: 'Теорема', Lemma: 'Лема', Figure: 'Слика', Table: 'Табела',
  References: 'Литература', Proof: 'Доказ'
}};

export const localeOptions = {'sr': {
  aliases: ['sr-rs', 'serbian'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
