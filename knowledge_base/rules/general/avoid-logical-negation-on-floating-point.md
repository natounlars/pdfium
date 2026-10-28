---
name: pdfium/avoid-logical-negation-on-floating-point
description: When checking whether float or double values are zero, explicitly compare against 0.0f or 0.0 instead of using logical negation (!) or boolean coercion
rubric: readability
severity: nit
---

**Rule.** Do not use logical negation (`!value`) or implicit boolean conversion
(`if (value)`) on floating-point variables (`float` or `double`). Explicitly
compare floating-point values against `0.0f` (or `0.0`) to clarify intent and
preserve type readability.

**Why.** Implicitly converting floating-point numbers to boolean obscures
variable types and masks potential precision or non-zero assumptions. Explicit
comparison against `0.0f` or `0.0` communicates that the operand is a
floating-point number rather than a boolean or pointer.

## Examples

Bad:

```cpp
// Bad: Logical negation or implicit boolean conversion on float.
if (!char_space || nItems < 3) {
  return 0.0f;
}
```

Good:

```cpp
// Good: Explicit comparison against floating-point literal.
if (char_space == 0.0f || nItems < 3) {
  return 0.0f;
}
```
