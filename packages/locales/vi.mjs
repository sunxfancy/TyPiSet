const months = ['tháng 1','tháng 2','tháng 3','tháng 4','tháng 5','tháng 6','tháng 7','tháng 8','tháng 9','tháng 10','tháng 11','tháng 12'];

export const locales = {'vi': {
  Theorem: 'Định lý', Lemma: 'Bổ đề', Figure: 'Hình', Table: 'Bảng',
  References: 'Tài liệu', Proof: 'Chứng minh'
}};

export const localeOptions = {'vi': {
  aliases: ['vi-vn', 'vietnamese'],
  formatDate: (y, month, day) => day + ' tháng ' + month + ' năm ' + y
}};
