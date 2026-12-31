const months = ['urtarrilaren','otsailaren','martxoaren','apirilaren','maiatzaren','ekainaren','uztailaren','abuztuaren','irailaren','urriaren','azaroaren','abenduaren'];

export const locales = {'eu': {
  Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Irudia', Table: 'Taula',
  References: 'Erreferentziak', Proof: 'Frogapena'
}};

export const localeOptions = {'eu': {
  aliases: ['eu-es', 'basque'],
  formatDate: (y, month, day) => y + '(e)ko ' + months[month - 1] + ' ' + day + 'a'
}};
