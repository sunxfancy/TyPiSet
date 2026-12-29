# 动态递归下降

构建脚本和领域包可以各自创建独立的文法。先注册规则，再把表达式编译成可反复采样的函数。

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

C++ 负责运算符最长匹配、优先级和完整输入校验。JS 桥接层将语义回调绑定到后缀序列。前缀规则在注册时记录固定顺序的表达式槽位和分隔词，求值时可以只执行选中的分支。输入文本不会作为 JS 执行。

原生调用方可使用 `typiset/syntax.hpp` 中的 `typiset::syntax::Grammar`。add 返回语义动作编号。处理每一项时，从栈顶取出 arity 个操作数，按源码顺序传给动作。编号 -1 表示将数值入栈。语法错误携带从零开始的 UTF-8 字节偏移。

每个文法最多注册 128 条规则，每条前缀模板最多 32 项。函数参数个数为 1–16，优先级为 1–64。单个表达式最多 8192 字节、96 个词元。一元运算、成对符号和函数调用示例见[测试](../tests/native_syntax.cpp)。
