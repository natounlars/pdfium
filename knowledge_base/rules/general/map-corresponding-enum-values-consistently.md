---
name: pdfium/map-corresponding-enum-values-consistently
description: When converting between related enum types in mapping functions or switch statements, map all corresponding enumerators directly rather than returning sentinels, or document intentional exceptions
rubric: correctness
severity: should_fix
---

**Rule.** In enum-to-enum mapping and conversion functions, map all
corresponding source enumerators to their equivalent target enumerators rather
than returning a sentinel or default value (such as `kNone` or `kUnknown`). If a
particular enumerator is intentionally unmapped or falls back to a sentinel
value to preserve specific legacy or compatibility behavior, add an explicit
comment explaining why.

**Why.** Returning sentinel or empty fallback values for enumerators that have
direct target counterparts causes silent data loss, dropped flags, or incorrect
type conversions. Explicit mapping ensures complete and consistent conversion
across all enumerators, while comments on intentional exceptions prevent future
regressions and clarify legacy quirks.

## Examples

Bad:

```cpp
FX_CharsetFlag FX_CharsetFlagForCharset(FX_Charset charset) {
  switch (charset) {
    case FX_Charset::kMSWin_Vietnamese:
      // Inadvertently returns sentinel instead of equivalent flag.
      return FX_CharsetFlag::kNone;
    case FX_Charset::kMSWin_Greek:
      return FX_CharsetFlag::kMSWin_Greek;
    default:
      return FX_CharsetFlag::kNone;
  }
}
```

Good:

```cpp
FX_CharsetFlag FX_CharsetFlagForCharset(FX_Charset charset) {
  switch (charset) {
    case FX_Charset::kMSWin_Vietnamese:
      return FX_CharsetFlag::kMSWin_Vietnamese;
    case FX_Charset::kMSWin_Greek:
      return FX_CharsetFlag::kMSWin_Greek;
    default:
      return FX_CharsetFlag::kNone;
  }
}
```
