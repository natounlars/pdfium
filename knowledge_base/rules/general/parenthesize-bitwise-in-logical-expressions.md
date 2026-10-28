---
name: pdfium/parenthesize-bitwise-in-logical-expressions
description: When combining bitwise operators (&, |, ^, <<, >>) with logical operators (&&, ||) or comparisons in expressions, explicitly parenthesize bitwise operations
rubric: readability
severity: nit
---

**Rule.** When combining bitwise operations (`&`, `|`, `^`, `<<`, `>>`) with
logical operators (`&&`, `||`) or comparisons (`==`, `!=`, `<`, `>`, `<=`, `>=`)
in boolean or conditional expressions, explicitly enclose the bitwise
expressions in parentheses. Do not rely on implicit C++ operator precedence
across mixed bitwise and logical or comparison expressions.

**Why.** In C++, bitwise operators have lower precedence than equality and
relational operators (e.g., `==` binds tighter than `&`), but higher precedence
than logical operators (e.g., `&` binds tighter than `&&`). Because precedence
rules involving bitwise operators are counterintuitive and frequently misread,
explicit parentheses make evaluation order unambiguous, eliminate confusion, and
prevent subtle logic bugs.

## Examples

Bad:

```cpp
// Missing parentheses around bitwise operations combined with logical or comparison operators
if (pDevice->GetDeviceCaps(FXDC_RENDER_CAPS) & FXRC_SHADING &&
    pDevice->DrawShading(*pPattern, mtMatrix, clip_rect_bbox, alpha)) {
  return;
}

if (properties_.states_ & WidgetState::kFocused && !rtCaret.IsEmpty()) {
  UpdateCaret();
}
```

Good:

```cpp
// Explicit parentheses around bitwise expressions make evaluation order unambiguous
if ((pDevice->GetDeviceCaps(FXDC_RENDER_CAPS) & FXRC_SHADING) &&
    pDevice->DrawShading(*pPattern, mtMatrix, clip_rect_bbox, alpha)) {
  return;
}

if ((properties_.states_ & WidgetState::kFocused) && !rtCaret.IsEmpty()) {
  UpdateCaret();
}
```
