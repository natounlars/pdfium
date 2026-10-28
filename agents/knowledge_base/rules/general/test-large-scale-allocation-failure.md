---
name: pdfium/test-large-scale-allocation-failure
description: When testing rendering or allocation APIs that accept scale factors or dimensions, include test cases verifying graceful failure on excessively large values
rubric: testing
severity: should_fix
---

**Rule.** When introducing or modifying APIs and rendering functions that
allocate resources (such as bitmaps) based on scale factors or dimension
parameters, include test cases verifying that excessively large scales or
dimensions fail gracefully (e.g. returning null or false) rather than causing
out-of-memory crashes, integer overflows, or hanging. Test finite large values
that exceed allocation limits in addition to zero, negative, and infinite or
max-limit edge cases.

**Why.** Extreme scale factors or oversized dimensions can produce dimensions
that exceed internal allocation limits. Testing finite large inputs verifies
that size calculation and allocation checks catch potential out-of-memory
conditions early and fail safely without crashing or hanging the process.

## Examples

Bad:

```cpp
// Bad: Only testing zero, negative, infinity, and max float.
EXPECT_FALSE(FPDFTextObj_GetRenderedBitmap(document(), page, text_object, 0));
EXPECT_FALSE(FPDFTextObj_GetRenderedBitmap(document(), page, text_object, -1));
EXPECT_FALSE(FPDFTextObj_GetRenderedBitmap(
    document(), page, text_object, std::numeric_limits<float>::max()));
```

Good:

```cpp
// Good: Also test a finite large scale that exceeds allocation limits.
EXPECT_FALSE(
    FPDFTextObj_GetRenderedBitmap(document(), page, text_object, 10000));
EXPECT_FALSE(FPDFTextObj_GetRenderedBitmap(
    document(), page, text_object, std::numeric_limits<float>::max()));
```
