export const locales = {'zh-CN': {
  Theorem: '定理', Lemma: '引理', Corollary: '推论', Proposition: '命题',
  Assumption: '假设', Definition: '定义', Example: '例', Remark: '注',
  Proof: '证明', Algorithm: '算法', Table: '表', Figure: '图', System: '方程组',
  Chart: '图表', Plot: '函数图', Measurement: '测量', Conversion: '换算',
  Reaction: '反应式', Flow: '流程图', Listing: '代码清单', Schedule: '进度表',
  Timing: '时序图', Sequence: '序列图', Circuit: '电路图', Sample: '样本',
  Input: '输入：', Output: '输出：', Equation: '公式 ',
  Mean: '均值', SampleSD: '样本标准差', Median: '中位数', Range: '范围', to: ' 至 ',
  and: ' 和 ', etAl: ' 等', listAnd: '、', page: '第 ', pages: '第 ',
  cited: '参见第 ', References: '参考文献'
}};

export const localeOptions = {'zh-CN': {
  aliases: ['zh', 'zh-hans', 'chinese'],
  formatDate: (y, month, day) => y + '年' + month + '月' + day + '日',
  heading: (ref, title) => ref + '  ' + title,
  academicHeading: (ref, title, proof) => ref + (title ? '（' + title + '）' : '') + (proof ? '：' : ''),
  joinList: items => items.join('、'),
  pluralize: name => name,
  pageWord: () => '页',
  pageReference: (marker, word) => marker + ' ' + word,
  stepReference: (ref, step) => ref + ' 第 ' + step + ' 行'
}};
