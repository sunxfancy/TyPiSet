const months = ['Ocak','Şubat','Mart','Nisan','Mayıs','Haziran','Temmuz','Ağustos','Eylül','Ekim','Kasım','Aralık'];

export const locales = {'tr': {
  Theorem: 'Teorem', Lemma: 'Lemma', Figure: 'Şekil', Table: 'Tablo',
  References: 'Kaynakça', Proof: 'İspat'
}};

export const localeOptions = {'tr': {
  aliases: ['tr-tr', 'turkish'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
