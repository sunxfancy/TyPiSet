const months = ['janvāris','februāris','marts','aprīlis','maijs','jūnijs','jūlijs','augusts','septembris','oktobris','novembris','decembris'];

export const locales = {'lv': {
  Theorem: 'Teorēma', Lemma: 'Lemma', Figure: 'Attēls', Table: 'Tabula',
  References: 'Literatūra', Proof: 'Pierādījums'
}};

export const localeOptions = {'lv': {
  aliases: ['lv-lv', 'latvian'],
  formatDate: (y, month, day) => y + '. gada ' + day + '. ' + months[month - 1]
}};
