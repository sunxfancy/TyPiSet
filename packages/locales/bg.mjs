const months = ['януари','февруари','март','април','май','юни','юли','август','септември','октомври','ноември','декември'];

export const locales = {'bg': {
  Theorem: 'Теорема', Lemma: 'Лема', Figure: 'Фигура', Table: 'Таблица',
  References: 'Литература', Proof: 'Доказателство'
}};

export const localeOptions = {'bg': {
  aliases: ['bg-bg', 'bulgarian'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
