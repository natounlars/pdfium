---
name: pdfium/set-enum-flags-in-switch-cases
description: When configuring object fields or flags based on an enum value, set fields directly within the relevant switch cases instead of separate enum comparisons
rubric: design
severity: nit
---

**Rule.** When configuring an object, struct, or state based on an enum value
alongside a switch statement over that enum, set enum-specific fields directly
within the respective `case` branches. Do not evaluate separate boolean equality
checks against the same enum outside the switch.

**Why.** Setting enum-specific flags directly inside switch cases centralizes
configuration logic for each enum variant, avoids redundant equality checks on
the same enum outside the switch, and relies cleanly on default member
initializers for unconfigured cases.

## Examples

Bad:

```cpp
// Redundant enum equality comparisons outside the switch:
conversion.swap_rgb_ = (action == JpxDecodeAction::kUseRgb ||
                        action == JpxDecodeAction::kConvertArgbToRgb);
conversion.convert_argb_to_rgb_ =
    (action == JpxDecodeAction::kConvertArgbToRgb);

switch (action) {
  case JpxDecodeAction::kUseRgb:
    // ...
    break;
  case JpxDecodeAction::kConvertArgbToRgb:
    // ...
    break;
}
```

Good:

```cpp
// Set enum-specific fields directly inside the respective switch cases:
switch (action) {
  case JpxDecodeAction::kUseRgb:
    conversion.swap_rgb_ = true;
    break;
  case JpxDecodeAction::kConvertArgbToRgb:
    conversion.swap_rgb_ = true;
    conversion.convert_argb_to_rgb_ = true;
    break;
}
```
