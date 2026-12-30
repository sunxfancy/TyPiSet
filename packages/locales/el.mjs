const months = ['Ιανουαρίου','Φεβρουαρίου','Μαρτίου','Απριλίου','Μαΐου','Ιουνίου','Ιουλίου','Αυγούστου','Σεπτεμβρίου','Οκτωβρίου','Νοεμβρίου','Δεκεμβρίου'];

export const locales = {'el': {
  Theorem: 'Θεώρημα', Lemma: 'Λήμμα', Figure: 'Σχήμα', Table: 'Πίνακας',
  References: 'Βιβλιογραφία', Proof: 'Απόδειξη'
}};

export const localeOptions = {'el': {
  aliases: ['el-gr', 'greek'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
