---
name: pdfium/avoid-unwrapping-checked-numeric-when-assigning-to-safe-nume
description: When initializing or assigning a CheckedNumeric or FX_SAFE_* variable from another safe numeric, assign directly without calling ValueOrDie() or ValueOrDefault().
rubric: readability
severity: nit
---

**Rule.** Do not call `.ValueOrDie()`, `.ValueOrDefault()`, or unwrap an
existing `CheckedNumeric` or `FX_SAFE_*` variable when initializing or assigning
to another checked numeric object. Assign or copy the safe numeric object
directly so that arithmetic overflow and error states propagate naturally
without premature aborts or redundant conversions.

**Why.** Calling `.ValueOrDie()` immediately crashes on overflow or invalid
state instead of propagating the invalid state through subsequent safe
arithmetic operations and validity checks (`IsValid()`, `AssignIfValid()`).
Direct assignment preserves the error state, avoids redundant unwrapping and
re-wrapping, and keeps safe arithmetic idiomatic.

## Examples

Bad:

```cpp
// Prematurely aborts on invalid state and redundantly repacks the value:
FX_SAFE_INT32 safe_max = max_colors.ValueOrDie();
safe_max += additional_colors;
```

Good:

```cpp
// Propagates overflow state safely and assigns directly:
FX_SAFE_INT32 safe_max = max_colors;
safe_max += additional_colors;
```
