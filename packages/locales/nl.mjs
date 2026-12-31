const months = ['januari','februari','maart','april','mei','juni','juli','augustus','september','oktober','november','december'];

export const locales = {'nl': {
  Theorem: 'Stelling', Lemma: 'Lemma', Figure: 'Figuur', Table: 'Tabel',
  References: 'Referenties', Proof: 'Bewijs'
}};

export const localeOptions = {'nl': {
  aliases: ['nl-nl', 'dutch'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
