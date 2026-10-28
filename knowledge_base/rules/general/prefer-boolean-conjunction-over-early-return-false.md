---
name: pdfium/prefer-boolean-conjunction-over-early-return-false
description: When a boolean-returning function executes an early return false guard before returning a boolean expression, combine them into a logical conjunction
rubric: readability
severity: nit
---

**Rule.** In boolean-returning functions with no intermediate statements or side
effects, simplify an early guard of the form `if (!cond) return false; return
expr;` into `return cond && expr;`. Direct conjunction return keeps control flow
concise and avoids unnecessary branching.

**Why.** Returning the logical conjunction directly eliminates redundant
branching and early returns, flattening control flow and making the exit
condition more concise and idiomatic.

## Examples

Bad:

```cpp
if (blend_type != BlendMode::kNormal)
  return false;
return m_PSRenderer.StretchDIBits(std::move(bitmap), color, dest_left,
                                  dest_top, dest_width, dest_height, options);
```

Good:

```cpp
return blend_type == BlendMode::kNormal &&
       m_PSRenderer.StretchDIBits(std::move(bitmap), color, dest_left,
                                 dest_top, dest_width, dest_height, options);
```
