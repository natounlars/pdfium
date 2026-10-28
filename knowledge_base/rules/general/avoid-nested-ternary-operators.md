---
name: pdfium/avoid-nested-ternary-operators
description: 'When selecting values across multiple conditions, avoid nested ternary operators (? : ... ? :); extract a helper function or use explicit if/else control flow.'
rubric: readability
severity: should_fix
---

**Rule.** Do not use nested or chained ternary operators (`? : ... ? : ...`).
Extract multi-branch conditional selection logic into a dedicated helper
function with early returns or use explicit `if`/`else` control flow.

**Why.** Nested ternary expressions are difficult to parse and maintain,
especially when formatted across multiple lines or combined with compound
boolean conditions. Dedicated helper functions or explicit `if`/`else`
statements clarify branch conditions and make control flow easy to follow.

## Examples

Bad:

```cpp
format = is_luminosity
             ? ((CFX_DefaultRenderDevice::SkiaIsDefaultRenderer() ||
                 CFX_DefaultRenderDevice::SkiaPathsIsDefaultRenderer())
                    ? FXDIB_Format::kRgb32
                    : FXDIB_Format::kRgb)
             : FXDIB_Format::k8bppMask;
```

Good:

```cpp
FXDIB_Format GetFormatForLuminosity(bool is_luminosity) {
  if (!is_luminosity) {
    return FXDIB_Format::k8bppMask;
  }
  if (CFX_DefaultRenderDevice::SkiaIsDefaultRenderer() ||
      CFX_DefaultRenderDevice::SkiaPathsIsDefaultRenderer()) {
    return FXDIB_Format::kRgb32;
  }
  return FXDIB_Format::kRgb;
}

// ...
format = GetFormatForLuminosity(is_luminosity);
```
