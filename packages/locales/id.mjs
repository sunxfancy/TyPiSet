const months = ['Januari','Februari','Maret','April','Mei','Juni','Juli','Agustus','September','Oktober','November','Desember'];

export const locales = {'id': {
  Theorem: 'Teorema', Lemma: 'Lemma', Figure: 'Gambar', Table: 'Tabel',
  References: 'Referensi', Proof: 'Bukti'
}};

export const localeOptions = {'id': {
  aliases: ['id-id', 'indonesian'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
