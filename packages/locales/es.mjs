const months = ['enero','febrero','marzo','abril','mayo','junio','julio','agosto','septiembre','octubre','noviembre','diciembre'];

export const locales = {'es': {
  Theorem: 'Teorema', Lemma: 'Lema', Corollary: 'Corolario', Proposition: 'Proposición',
  Assumption: 'Supuesto', Definition: 'Definición', Example: 'Ejemplo', Remark: 'Observación',
  Proof: 'Demostración', Algorithm: 'Algoritmo', Table: 'Tabla', Figure: 'Figura', System: 'Sistema',
  Chart: 'Gráfico', Plot: 'Curva', Measurement: 'Medida', Conversion: 'Conversión',
  Reaction: 'Reacción', Flow: 'Flujo', Listing: 'Listado', Schedule: 'Plan',
  Timing: 'Tiempos', Sequence: 'Secuencia', Circuit: 'Circuito', Sample: 'Muestra',
  Input: 'Entrada: ', Output: 'Salida: ', Equation: 'Ecuación ',
  Mean: 'Media', SampleSD: 'DE muestral', Median: 'Mediana', Range: 'Rango', to: ' a ',
  and: ' y ', etAl: ' et al.', listAnd: ' y ', page: 'página ', pages: 'páginas ',
  cited: 'citado en la p. ', References: 'Referencias'
}};

export const localeOptions = {'es': {
  aliases: ['es-es', 'spanish'],
  formatDate: (y, month, day) => day + ' de ' + months[month - 1] + ' de ' + y
}};
