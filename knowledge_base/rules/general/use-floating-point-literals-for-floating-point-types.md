---
name: pdfium/use-floating-point-literals-for-floating-point-types
description: When initializing float or double variables, structs, or passing floating-point arguments, use floating-point literals with decimal points rather than integer literals
rubric: readability
severity: nit
---

**Rule.** Use explicit floating-point literals (such as 1.0 for double or 1.0f
for float) rather than integer literals (such as 1) when initializing float or
double variables, populating floating-point structs (such as FS_RECTF,
RectDouble, or CFX_FloatRect), or passing floating-point arguments. Ensure all
components in brace-enclosed coordinate or matrix initializers use explicit
decimal points.

**Why.** Using explicit floating-point literals clarifies author intent, makes
numeric types immediate to readers without inspecting struct or parameter
declarations, and avoids implicit integer-to-floating-point conversions.

## Examples

Bad:

```cpp
// Implicit conversion from integer literals in struct and variable initialization.
CompareFS_RECT_DOUBLE({1, 4, 2, 3}, {left, top, right, bottom});
FS_RECTF rect = {0, 0, 100, 200};
double scale = 1;
```

Good:

```cpp
// Explicit double and float literals clarify floating-point types.
CompareFS_RECT_DOUBLE({1.0, 4.0, 2.0, 3.0}, {left, top, right, bottom});
FS_RECTF rect = {0.0f, 0.0f, 100.0f, 200.0f};
double scale = 1.0;
```
