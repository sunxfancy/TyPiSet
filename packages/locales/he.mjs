const months = ['בינואר','בפברואר','במרץ','באפריל','במאי','ביוני','ביולי','באוגוסט','בספטמבר','באוקטובר','בנובמבר','בדצמבר'];

export const locales = {'he': {
  Theorem: 'משפט', Lemma: 'למה', Figure: 'איור', Table: 'טבלה',
  References: 'מקורות', Proof: 'הוכחה'
}};

export const localeOptions = {'he': {
  aliases: ['he-il', 'hebrew'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
