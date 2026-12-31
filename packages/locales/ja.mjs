export const locales = {'ja': {
  Theorem: '定理', Lemma: '補題', Corollary: '系', Proposition: '命題',
  Assumption: '仮定', Definition: '定義', Example: '例', Remark: '注意',
  Proof: '証明', Algorithm: 'アルゴリズム', Table: '表', Figure: '図', System: '連立',
  Chart: '図表', Plot: 'グラフ', Measurement: '測定', Conversion: '換算',
  Reaction: '反応', Flow: '流れ', Listing: 'リスト', Schedule: '予定',
  Timing: 'タイミング', Sequence: 'シーケンス', Circuit: '回路', Sample: '標本',
  Input: '入力：', Output: '出力：', Equation: '式 ',
  Mean: '平均', SampleSD: '標本SD', Median: '中央値', Range: '範囲', to: ' から ',
  and: ' と ', etAl: ' ら', listAnd: '、', page: 'ページ ', pages: 'ページ ',
  cited: '参照 ', References: '参考文献'
}};

export const localeOptions = {'ja': {
  aliases: ['ja-jp', 'japanese'],
  formatDate: (y, month, day) => y + '年' + month + '月' + day + '日',
  heading: (ref, title) => ref + '  ' + title,
  academicHeading: (ref, title, proof) => ref + (title ? '（' + title + '）' : '') + (proof ? '：' : ''),
  joinList: items => items.join('、'),
  pluralize: name => name,
  stepReference: (ref, step) => ref + ' 第' + step + '行'
}};
