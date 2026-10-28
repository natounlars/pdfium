---
name: pdfium/fpdfsdk/pass-zero-for-default-save-flags
description: When calling FPDF_SaveAsCopy or FPDF_SaveWithVersion without special save options, pass 0 for flags rather than specific mode flags like FPDF_NO_INCREMENTAL
rubric: readability
severity: nit
---

**Rule.** When calling `FPDF_SaveAsCopy()` or `FPDF_SaveWithVersion()` and no
special saving options (such as `FPDF_INCREMENTAL` or `FPDF_SUBSET_NEW_FONTS`)
are required, pass `0` for the `flags` parameter. Reserve explicit flags such as
`FPDF_NO_INCREMENTAL` or `FPDF_INCREMENTAL` for test cases or callers
specifically exercising those saving behaviors.

**Why.** In `FPDF_SaveAsCopy()` and `FPDF_SaveWithVersion()`, `0` is the
documented default flag value representing standard document serialization with
default options. Passing explicit flags like `FPDF_NO_INCREMENTAL` in standard
save calls is redundant, misleads readers into thinking non-default saving
behavior is under test, and diverges from standard project conventions.

## Examples

Bad:

```cpp
// Saving document copy with default options.
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, FPDF_NO_INCREMENTAL));
```

Good:

```cpp
// Saving document copy with default options.
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
```
