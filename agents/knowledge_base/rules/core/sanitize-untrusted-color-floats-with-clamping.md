---
name: pdfium/core/sanitize-untrusted-color-floats-with-clamping
description: When converting float color components from untrusted PDF data into graphics backend structures (such as SkColor4f), clamp values to [0.0f, 1.0f] to sanitize inputs
rubric: safety
severity: should_fix
---

**Rule.** When converting or passing floating-point color components parsed from
untrusted PDF data into graphics backend structures (such as SkColor4f or
CFX_Color), sanitize the components by clamping them to the range [0.0f, 1.0f]
(e.g. via std::clamp(val, 0.0f, 1.0f)).

**Why.** PDF data is untrusted and may contain negative, out-of-range, or
extreme float color values. Clamping color components to [0.0f, 1.0f] prevents
backend device driver rendering errors, unexpected shader anomalies, or visual
artifacts.

## Examples

Bad:

```cpp
// Unsanitized float color values from PDF shading stream passed to SkColor4f.
SkColor4f color = {values[0], values[1], values[2], 1.0f};
colors.push_back(color);
```

Good:

```cpp
// Sanitize untrusted PDF float color components before passing to backend.
SkColor4f color = {std::clamp(values[0], 0.0f, 1.0f),
                   std::clamp(values[1], 0.0f, 1.0f),
                   std::clamp(values[2], 0.0f, 1.0f),
                   1.0f};
colors.push_back(color);
```
