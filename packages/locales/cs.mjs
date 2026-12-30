const months = ['ledna','února','března','dubna','května','června','července','srpna','září','října','listopadu','prosince'];

export const locales = {'cs': {
  Theorem: 'Věta', Lemma: 'Lemma', Figure: 'Obrázek', Table: 'Tabulka',
  References: 'Reference', Proof: 'Důkaz'
}};

export const localeOptions = {'cs': {
  aliases: ['cs-cz', 'czech'],
  formatDate: (y, month, day) => day + '. ' + months[month - 1] + ' ' + y
}};
