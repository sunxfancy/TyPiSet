// C++ owns tokenization, rule validation, precedence and recursive descent.
// Only trusted package callbacks build evaluators from the parsed terms.
import {newGrammar} from 'typiset:native';

export function grammar() {
  const parser = newGrammar(), actions = [];
  function add(kind, name, priority, right, action, pattern = []) {
    if (typeof action !== 'function') throw TypeError('Expected semantic action');
    const index = parser.add(kind, name, priority, right, ...pattern);
    actions[index] = action;
    return api;
  }
  function evaluator(fn) {
    if (typeof fn !== 'function') throw TypeError('Expected function');
    return args => args.length === 1 ? x => fn(args[0](x)) :
      x => fn(...args.map(arg => arg(x)));
  }
  const api = {
    infix(name, precedence, assoc, fn) {
      if (!['left','right'].includes(assoc)) throw TypeError('Invalid associativity');
      if (typeof fn !== 'function') throw TypeError('Expected function');
      return add(0, name, precedence, assoc === 'right', ([a,b]) => x => fn(a(x), b(x)));
    },
    unary(name, precedence, fn) { return add(1, name, precedence, false, evaluator(fn)); },
    call(name, arity, fn) { return add(2, name, arity, false, evaluator(fn)); },
    surround(name, fn) { return add(3, name, 0, false, evaluator(fn)); },
    prefix(name, define) {
      // Record a fixed template once. The resulting evaluator can be lazy,
      // so an unselected conditional branch need never run.
      const pattern = [];
      let frame;
      const evaluate = define({
        read() {
          const i = pattern.filter(s => s === '').length;
          pattern.push('');
          return x => frame[i](x);
        },
        expect(word) {
          if (!word) throw Error('Empty delimiter');
          pattern.push(word);
        }
      });
      if (typeof evaluate !== 'function') throw TypeError('Expected prefix evaluator');
      return add(4, name, 0, false, args => x => {
        const saved = frame;
        frame = args;
        try { return evaluate(x); } finally { frame = saved; }
      }, pattern);
    },
    atom(name, fn) {
      if (typeof fn !== 'function') throw TypeError('Expected function');
      return add(5, name, 0, false, () => fn);
    },
    expression(source) {
      const terms = parser.parse(source), stack = [];
      for (let i = 0; i < terms.length; i += 2) {
        const id = terms[i], value = terms[i+1];
        stack.push(id < 0 ? () => value : actions[id](stack.splice(stack.length-value, value)));
      }
      return stack[0];
    }
  };
  return Object.freeze(api);
}
