@import listings
@article
@page 700 900 50 1 12

# Listings coverage

@language Tiny keywords=loop,halt

The bracket form follows.

[language=python] print(add)

@inline [language=python] print(add)

@input [language=python] sample.py

:::code #flex [language=python columns=flexible] Flexible columns
def	loop():
	halt = True
	return halt
:::

:::code #fixed [language=python columns=fixed] Fixed columns
def	loop():
	halt = True
	return halt
:::

:::code #custom [language=Tiny style=boldkeywords] Custom keywords
loop halt start
:::

:::code #frame [language=python style=boxed frame=single xleftmargin=18 escape=@@ emph=add showspaces=true] Framed listing
def add(a, b):
    @@Shown as surrounding text.@@
    return a + b
:::

:::code #chars [language=python frame=single] Special characters
print("α ≤ β → ∞")
:::

:::code #multi [language=python multicols=2] Two columns
alpha
beta
gamma
delta
:::

See [#flex:2] and [#frame:3].

:::code #slice [start=10 lines=2-3] Printed range
alpha
beta
gamma
delta
:::

@lstindex

@listoflistings
