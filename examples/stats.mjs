export const styles = {
  callout({attrs}) {
    return {
      'margin-left': attrs.ref === 'units' ? '24pt' : '12pt',
      'font-weight': 'bold'
    };
  }
};

export default {
  sample: {
    label: 'Sample', counter: 'sample',
    parse({body, title, reference}, node) {
      const match = /^([a-z]+):\s*(\d+(?:,\s*\d+)*)$/.exec(body);
      if (!match) throw Error('Expected unit: 10, 20, ...');
      const values = match[2].split(',').map(Number);
      if (!values.every(Number.isSafeInteger)) throw Error('Invalid sample');
      const sum = values.reduce((a,b) => a + b, 0);
      if (!Number.isSafeInteger(sum)) throw Error('Sum exceeds integer precision');
      return [
        node.heading(reference + '. ' + title + ' (' + match[1] + ')'),
        node.equation('\\bar{x}=\\frac{' + values.join('+') + '}{' +
          values.length + '}=' + sum / values.length)
      ];
    }
  }
};
