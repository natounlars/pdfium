---
name: pdfium/use-domain-variable-names-for-components
description: When parsing, extracting, or decomposing multi-component values (such as color channels or coordinates), use domain-meaningful variable names instead of generic numbered identifiers
rubric: readability
severity: nit
---

**Rule.** When parsing, extracting, or decomposing multi-component values with
distinct semantic roles (such as color spaces, coordinate points, or geometric
dimensions), use domain-specific variable names (such as `gray`, `r`/`g`/`b`,
`c`/`m`/`y`/`k`, or `x`/`y`/`width`/`height`) rather than generic numbered
identifiers (such as `fc0`/`fc1` or `val0`/`val1`).

**Why.** Generic numbered identifiers obscure the distinct semantic role of each
component and increase the risk of transposition or mapping errors when passing
values to constructors or helpers. Domain-meaningful names communicate intent
clearly and make parameter ordering immediately recognizable to readers.

## Examples

Bad:

```cpp
if (FindTagParamFromStart(&syntax, "rg", 3)) {
  float fc0 = StringToFloat(syntax.GetWord());
  float fc1 = StringToFloat(syntax.GetWord());
  float fc2 = StringToFloat(syntax.GetWord());
  return CFX_Color::MakeRGB(fc0, fc1, fc2);
}
```

Good:

```cpp
if (FindTagParamFromStart(&syntax, "rg", 3)) {
  float r = StringToFloat(syntax.GetWord());
  float g = StringToFloat(syntax.GetWord());
  float b = StringToFloat(syntax.GetWord());
  return CFX_Color::MakeRGB(r, g, b);
}
```
