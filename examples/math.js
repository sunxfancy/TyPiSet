const {inline,display,ref} = typiset.math;
const preview = typiset.math.render(String.raw`\sqrt{ab}`, {display:true});
if (preview.width <= 0 || !preview.svg.includes('<svg')) throw Error("Missing math preview");
markdown + "\n\n## Generated example\n\n" +
  "For " + inline("a,b > 0") + ", the geometric mean in " + ref("eq:mean") +
  " cannot exceed the arithmetic mean." +
  display(String.raw`\sqrt{ab}\leq\frac{a+b}{2}`, {label:"eq:mean"});
