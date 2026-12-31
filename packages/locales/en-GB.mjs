const months = ['January','February','March','April','May','June','July','August','September','October','November','December'];

export const locales = {'en-GB': {}};

export const localeOptions = {'en-GB': {
  aliases: ['en-uk', 'british', 'ukenglish'],
  formatDate: (y, month, day) => day + ' ' + months[month - 1] + ' ' + y
}};
