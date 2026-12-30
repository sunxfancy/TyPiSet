const months = ['Eanáir','Feabhra','Márta','Aibreán','Bealtaine','Meitheamh','Iúil','Lúnasa','Meán Fómhair','Deireadh Fómhair','Samhain','Nollaig'];

export const locales = {'ga': {
  Theorem: 'Teoirim', Lemma: 'Lemma', Figure: 'Fíor', Table: 'Tábla',
  References: 'Tagairtí', Proof: 'Cruthúnas'
}};

export const localeOptions = {'ga': {
  aliases: ['ga-ie', 'irish'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
