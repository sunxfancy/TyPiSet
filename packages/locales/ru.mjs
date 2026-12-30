const months = ['января','февраля','марта','апреля','мая','июня','июля','августа','сентября','октября','ноября','декабря'];

export const locales = {'ru': {
  Theorem: 'Теорема', Lemma: 'Лемма', Figure: 'Рисунок', Table: 'Таблица',
  References: 'Литература', Proof: 'Доказательство'
}};

export const localeOptions = {'ru': {
  aliases: ['ru-ru', 'russian'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
