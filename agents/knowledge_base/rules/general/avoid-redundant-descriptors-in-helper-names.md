---
name: pdfium/avoid-redundant-descriptors-in-helper-names
description: When naming helper functions and verification utilities, omit redundant descriptive words when the function's parameters and purpose already make the verified attributes obvious
rubric: readability
severity: should_fix
---

**Rule.** Do not include redundant descriptive words or attribute qualifiers
(such as `Sides` or `Values`) in helper and test verification function names
when the parameter types and function purpose already make the verified
attributes clear. Name helpers concisely after their action and distinguishing
quality (such as `VerifyFloatRectExact` or `VerifyFloatRectNear`).

**Why.** Redundant descriptors add verbosity without conveying new information,
as verifying a compound object (such as a rectangle) already implies checking
its boundary coordinates. Concise names keep call sites clean and emphasize the
distinguishing mode or tolerance rather than repeating obvious properties.

## Examples

Bad:

```cpp
void VerifyFloatRectSides(float left,
                          float bottom,
                          float right,
                          float top,
                          const CFX_FloatRect& rect) {
  EXPECT_FLOAT_EQ(left, rect.left);
  EXPECT_FLOAT_EQ(bottom, rect.bottom);
  EXPECT_FLOAT_EQ(right, rect.right);
  EXPECT_FLOAT_EQ(top, rect.top);
}
```

Good:

```cpp
void VerifyFloatRectExact(float left,
                          float bottom,
                          float right,
                          float top,
                          const CFX_FloatRect& rect) {
  EXPECT_FLOAT_EQ(left, rect.left);
  EXPECT_FLOAT_EQ(bottom, rect.bottom);
  EXPECT_FLOAT_EQ(right, rect.right);
  EXPECT_FLOAT_EQ(top, rect.top);
}
```
