const months = ['januar','februar','marec','april','maj','junij','julij','avgust','september','oktober','november','december'];

export const locales = {'sl': {
  Theorem: 'Izrek', Lemma: 'Lema', Figure: 'Slika', Table: 'Preglednica',
  References: 'Literatura', Proof: 'Dokaz'
}};

export const localeOptions = {'sl': {
  aliases: ['sl-si', 'slovenian'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
