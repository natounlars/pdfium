---
name: pdfium/prefer-fxcrt-to-underlying-for-enum-conversions
description: When converting enumeration values to their underlying integral types for bitwise operations or indexing, use fxcrt::to_underlying instead of explicit static_cast
rubric: readability
severity: should_fix
---

**Rule.** When converting scoped or unscoped enumeration values to their
underlying integral types (such as for bitwise masks, array indexing,
serialization, or static assertions), use `fxcrt::to_underlying()` (or
`std::to_underlying()`) from `#include "core/fxcrt/to_underlying.h"`. Avoid
explicit `static_cast<int>(...)`, `static_cast<uint32_t>(...)`, or
`static_cast<std::underlying_type_t<E>>(...)`.

**Why.** Calling `fxcrt::to_underlying()` (PDFium's C++23 `std::to_underlying`
equivalent) clearly communicates intent and automatically deduces the underlying
integer type. This avoids hardcoding specific integral types (such as `int` or
`uint32_t`) and prevents brittle type casts from desynchronizing or introducing
subtle bugs if the enum definition changes.

## Examples

Bad:

```cpp
// Bad: explicit static_cast to hardcoded integral types.
if (pWidget->GetStyleExts() & static_cast<uint32_t>(HighlightStyle::kOutline)) {
  DrawOutline();
}
if (device_->GetDeviceCaps(DeviceCapsId::kRenderCaps) &
    static_cast<int>(RenderCapsFlag::kGetBits)) {
  // ...
}
```

Good:

```cpp
#include "core/fxcrt/to_underlying.h"

// Good: fxcrt::to_underlying deduces the underlying integer type automatically.
if (pWidget->GetStyleExts() & fxcrt::to_underlying(HighlightStyle::kOutline)) {
  DrawOutline();
}
if (device_->GetDeviceCaps(DeviceCapsId::kRenderCaps) &
    fxcrt::to_underlying(RenderCapsFlag::kGetBits)) {
  // ...
}
```
