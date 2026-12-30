const months = ['tammikuuta','helmikuuta','maaliskuuta','huhtikuuta','toukokuuta','kesäkuuta','heinäkuuta','elokuuta','syyskuuta','lokakuuta','marraskuuta','joulukuuta'];

export const locales = {'fi': {
  Theorem: 'Lause', Lemma: 'Lemma', Figure: 'Kuva', Table: 'Taulukko',
  References: 'Viitteet', Proof: 'Todistus'
}};

export const localeOptions = {'fi': {
  aliases: ['fi-fi', 'finnish'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
