const months = ['siječnja','veljače','ožujka','travnja','svibnja','lipnja','srpnja','kolovoza','rujna','listopada','studenoga','prosinca'];

export const locales = {'hr': {
  Theorem: 'Teorem', Lemma: 'Lema', Figure: 'Slika', Table: 'Tablica',
  References: 'Literatura', Proof: 'Dokaz'
}};

export const localeOptions = {'hr': {
  aliases: ['hr-hr', 'croatian'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
