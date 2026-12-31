const months = ['gennaio','febbraio','marzo','aprile','maggio','giugno','luglio','agosto','settembre','ottobre','novembre','dicembre'];

export const locales = {'it': {
  Theorem: 'Teorema', Lemma: 'Lemma', Figure: 'Figura', Table: 'Tabella',
  References: 'Riferimenti', Proof: 'Dimostrazione'
}};

export const localeOptions = {'it': {
  aliases: ['it-it', 'italian'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
