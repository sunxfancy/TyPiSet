const months = ['січня','лютого','березня','квітня','травня','червня','липня','серпня','вересня','жовтня','листопада','грудня'];

export const locales = {'uk': {
  Theorem: 'Теорема', Lemma: 'Лема', Figure: 'Рисунок', Table: 'Таблиця',
  References: 'Література', Proof: 'Доведення'
}};

export const localeOptions = {'uk': {
  aliases: ['uk-ua', 'ukrainian'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
