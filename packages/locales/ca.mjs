const months = ['gener','febrer','març','abril','maig','juny','juliol','agost','setembre','octubre','novembre','desembre'];

export const locales = {'ca': {
  Theorem: 'Teorema', Lemma: 'Lema', Figure: 'Figura', Table: 'Taula',
  References: 'Referències', Proof: 'Demostració'
}};

export const localeOptions = {'ca': {
  aliases: ['ca-es', 'catalan'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' de ' + y
}};
