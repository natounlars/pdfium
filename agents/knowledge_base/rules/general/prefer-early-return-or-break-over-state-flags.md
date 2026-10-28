---
name: pdfium/prefer-early-return-or-break-over-state-flags
description: Handle conditional outcomes, assignments, or terminal logic directly within branches or early returns/breaks instead of tracking intermediate boolean flags for downstream evaluation
rubric: readability
severity: should_fix
---

**Rule.** When handling branching, divergent, or terminal conditional logic
(such as in `if`/`else` blocks or `switch` statements), execute actions, assign
target variables, or exit immediately using early `return`, `break`, or
`continue` where the condition is evaluated. Do not introduce intermediate
boolean or state flags (e.g., `use_two_colors`, `convert`, `handled`, `done`)
solely to split execution, defer handling to downstream conditional blocks, or
select values via post-branch ternary operators (`?:`). Additionally, assign,
construct, or return target values directly inside each branch or `case` label
rather than storing a flag for post-branch assignment.

**Why.** Directly handling logic or assigning target values within branches
narrows variable scope, eliminates unnecessary mutable local state and redundant
state-tracking flags, and avoids fragmented downstream conditionals, debug
assertions (`DCHECK`), or post-branch ternary checks. This keeps control flow
symmetrical, explicit, and co-located with conditions.

## Examples

Bad:

```cpp
// Variant 1: Intermediate boolean flag for post-branch ternary assignment
bool convert;
switch (pSource->GetFormat()) {
  case FXDIB_Format::k1bppMask:
  case FXDIB_Format::k1bppRgb:
    convert = true;
    break;
  case FXDIB_Format::kArgb:
  case FXDIB_Format::kRgb:
    convert = false;
    break;
  default:
    return nullptr;
}
RetainPtr<CFX_DIBitmap> bitmap =
    convert ? pSource->ConvertTo(FXDIB_Format::kRgb) : pSource->Realize();

// Variant 2: State flag deferring terminal break/return to downstream checks
bool use_two_colors = true;
if (condition) {
  use_two_colors = CheckColors();
  if (use_two_colors) {
    color0 = FXARGB_R(palette_color0);
  }
}
if (use_two_colors) {
  break;
}
dst32_storage = Fill32BppDestStorage(pSource);
break;
```

Good:

```cpp
// Variant 1: Assign directly within branches/cases
RetainPtr<CFX_DIBitmap> bitmap;
switch (pSource->GetFormat()) {
  case FXDIB_Format::k1bppMask:
  case FXDIB_Format::k1bppRgb:
    bitmap = pSource->ConvertTo(FXDIB_Format::kRgb);
    break;
  case FXDIB_Format::kArgb:
  case FXDIB_Format::kRgb:
    bitmap = pSource->Realize();
    break;
  default:
    return nullptr;
}

// Variant 2: Handle terminal branch immediately with early break/return
if (condition) {
  if (!CheckColors()) {
    dst32_storage = Fill32BppDestStorage(pSource);
    break;
  }
  color0 = FXARGB_R(palette_color0);
}
break;
```
