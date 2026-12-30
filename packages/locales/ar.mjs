const months = ['يناير','فبراير','مارس','أبريل','مايو','يونيو','يوليو','أغسطس','سبتمبر','أكتوبر','نوفمبر','ديسمبر'];

export const locales = {'ar': {
  Theorem: 'مبرهنة', Lemma: 'توطئة', Figure: 'شكل', Table: 'جدول',
  References: 'المراجع', Proof: 'برهان'
}};

export const localeOptions = {'ar': {
  aliases: ['ar-sa', 'arabic'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
