---
name: pdfium/core/do-not-reuse-cpvt-variabletext-across-loops
description: When formatting variable text or generating annotations in loops, instantiate CPVT_VariableText per iteration rather than hoisting and calling Initialize() to reset state
rubric: correctness
severity: should_fix
---

**Rule.** Do not hoist a `CPVT_VariableText` instance outside of loops expecting
repeated calls to `Initialize()` to reset its state. Instantiate a separate
`CPVT_VariableText` inside the loop for each item or iteration, while hoisting
reusable providers or font maps as needed.

**Why.** `CPVT_VariableText::Initialize()` checks whether the instance is
already initialized and returns early without clearing sections, lines, or text
layout state. Reusing the same instance across loop iterations causes state from
earlier iterations to accumulate and corrupt subsequent formatting outputs.

## Examples

Bad:

```cpp
CPVT_VariableText::Provider provider(&map);
CPVT_VariableText vt(&provider);
for (const auto& item : items) {
  vt.SetPlateRect(rect);
  vt.SetFontSize(font_size);
  vt.Initialize();
  vt.SetText(item);
}
```

Good:

```cpp
CPVT_VariableText::Provider provider(&map);
for (const auto& item : items) {
  CPVT_VariableText vt(&provider);
  vt.SetPlateRect(rect);
  vt.SetFontSize(font_size);
  vt.Initialize();
  vt.SetText(item);
}
```
