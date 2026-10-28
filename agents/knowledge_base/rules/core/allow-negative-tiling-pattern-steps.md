---
name: pdfium/core/allow-negative-tiling-pattern-steps
description: When validating PDF tiling pattern XStep and YStep intervals, permit negative step values and only reject zero or non-finite values
rubric: correctness
severity: should_fix
---

**Rule.** When validating PDF tiling pattern `XStep` and `YStep` values (or step
intervals), do not reject negative values (such as via `step <= 0.0f`). The PDF
specification (ISO 32000) permits negative step displacements to define tiling
direction; only zero (`step == 0.0f`) and non-finite values
(`!std::isfinite(step)`) must be rejected to prevent division by zero or
infinite rendering loops.

**Why.** ISO 32000 defines `XStep` and `YStep` as signed horizontal and vertical
displacements between pattern cells, where negative values indicate reverse
tiling direction. Rejecting negative steps prematurely causes valid PDF tiling
patterns to fail to parse or render.

## Examples

Bad:

```cpp
const float x_step = pattern->x_step();
const float y_step = pattern->y_step();
if (!std::isfinite(x_step) || !std::isfinite(y_step) || x_step <= 0.0f ||
    y_step <= 0.0f) {
  return nullptr;
}
```

Good:

```cpp
const float x_step = pattern->x_step();
const float y_step = pattern->y_step();
if (!std::isfinite(x_step) || !std::isfinite(y_step) || x_step == 0.0f ||
    y_step == 0.0f) {
  return nullptr;
}
```
