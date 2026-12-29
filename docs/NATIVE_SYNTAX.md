# Dynamic recursive descent

Each build script or package can create an independent grammar. Register rules before compiling an expression. The resulting function can be sampled repeatedly.

```js
const g = typiset.grammar()
  .atom('x', x => x)
  .infix('**', 3, 'right', Math.pow)
  .prefix('if', ({read, expect}) => {
    const test = read();
    expect('then');
    const yes = read();
    expect('else');
    const no = read();
    return x => test(x) ? yes(x) : no(x);
  });
const f = g.expression('if x then x**2 else 1');
f(3); // 9
```

C++ handles longest operator matching, precedence and full input validation. The JS bridge binds callbacks to postfix terms. Prefix definitions record a fixed sequence of expression slots and delimiter words at registration time. Branch evaluation can be lazy. Input never runs as JavaScript.

Use `typiset::syntax::Grammar` in `typiset/syntax.hpp` directly for native callers. The index returned by add identifies a semantic action. Pop arity operands in source order for each term. Rule -1 pushes a number. Syntax errors carry a zero-based UTF-8 byte offset.

Limits per grammar are 128 rules, 32 entries per prefix pattern, function arity 1–16 and precedence 1–64. Each expression accepts up to 8192 bytes and 96 tokens. See [the tests](../tests/native_syntax.cpp) for unary, surround and call examples.
