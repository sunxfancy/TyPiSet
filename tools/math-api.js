// Also embedded into the QuickJS build context by CMake.
globalThis.typiset = Object.freeze({
  math: Object.freeze({
    render(tex, {display = false} = {}) {
      if (typeof tex !== 'string' || typeof display !== 'boolean')
        throw new TypeError('Expected TeX and a boolean display option');
      return __renderMath(JSON.stringify({tex, display}));
    },
    inline(tex) {
      if (typeof tex !== 'string' || !tex.trim() || /[\r\n]/.test(tex))
        throw new TypeError('Expected one line of TeX');
      return '\\(' + tex + '\\)';
    },
    display(tex, { label } = {}) {
      if (typeof tex !== 'string' || !tex.trim()) throw new TypeError('Expected TeX');
      if (label !== undefined && !/^[\w:.-]+$/.test(label))
        throw new TypeError('Invalid equation label');
      return '\n\n\\[' + tex + (label ? '\\label{' + label + '}' : '') + '\\]\n\n';
    },
    ref(label) {
      if (typeof label !== 'string' || !/^[\w:.-]+$/.test(label))
        throw new TypeError('Invalid equation label');
      return '\\eqref{' + label + '}';
    }
  })
});
