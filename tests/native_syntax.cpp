#include <typiset/typiset.hpp>
#include <zeroerr/assert.h>
#include <zeroerr/unittest.h>

TEST_CASE("native descent: extension corpus, lazy branches and byte offsets") {
    auto doc = typiset::compile(R"cases(2+3*4	14
2^3^2	512
-x^2	-9
2^-2	0.25
2**3**2	512
2**3^2	512
2 * 3 ** 2	18
-2**2	-4
2**-2	0.25
10%4*3	6
20%6%3	2
max(x,2)	3
max(1,max(3,7))	7
max(x**2,4)%5	4
max(2, 3) ** 2	9
|x-5| + 2	4
|-2**2|	4
||-3||	3
max(|x-7|,1)	4
1.5e1%4	3
.5**2	0.25
2***3	!3
max(2)	!5
max(,2)	!4
max(1,2,3)	!7
|x+1	!4
1 2	!2
2 **	!4
1 + @	!4
x% %2	!3
maxx(1,2)	!0
(2+3	!4
max(1,)	!6
if x then 1 else 2	1
if 0 then 1 else 2 + 3 * 4	14
2 * if 1 then 4 else 6	8
if x-3 then 4 else max(5,x)	5
if 1 then if 0 then 2 else 3 else 4	3
if 0 then 2 else if x then |x-8| else 0	5
(if x then x else 0)**2	9
if 1 then 2	!11
if 1 2 else 3	!5
if then 1 else 2	!3
)cases",
                                {.script = R"js(
const g = typiset.grammar().atom('x', x=>x).unary('-',3,x=>-x)
  .infix('+',1,'left',(a,b)=>a+b).infix('-',1,'left',(a,b)=>a-b)
  .infix('*',2,'left',(a,b)=>a*b).infix('%',2,'left',(a,b)=>a%b)
  .infix('^',3,'right',Math.pow).infix('**',3,'right',Math.pow)
  .call('max',2,Math.max).surround('|',Math.abs)
  .prefix('if',({read,expect})=>{
    const cond=read(); expect('then'); const yes=read(); expect('else'); const no=read();
    return x=>cond(x)?yes(x):no(x);
  });
for(const row of markdown.trim().split(/\r?\n/)){
  const [source,expected]=row.split('\t');
  let actual;
  try { actual=String(g.expression(source)(3)); }
  catch(error){actual='!'+error.offset;}
  if(actual!==expected)throw Error(row+' got '+actual);
}
g.atom('fail',()=>{throw Error('eager evaluation')});
if(g.expression('if 1 then x else fail')(7)!==7)throw Error('branch');
for(const run of [()=>g.atom('x',()=>1),()=>typiset.grammar().expression('x'),
                   ()=>g.expression('1+'.repeat(100)+'2')]){
  let failed=false;
  try {run()} catch(e){failed=true}
  if(!failed)throw Error('missing rejection');
}
'ok'
)js"});
    CHECK(doc.blocks.at(0).text == "ok");
}
