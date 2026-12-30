const months = ['Ionawr','Chwefror','Mawrth','Ebrill','Mai','Mehefin','Gorffennaf','Awst','Medi','Hydref','Tachwedd','Rhagfyr'];

export const locales = {'cy': {
  Theorem: 'Theorem', Lemma: 'Lemma', Figure: 'Ffigur', Table: 'Tabl',
  References: 'Cyfeiriadau', Proof: 'Prawf'
}};

export const localeOptions = {'cy': {
  aliases: ['cy-gb', 'welsh'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
