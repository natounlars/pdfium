---
name: pdfium/fpdfsdk/verify-return-value-before-reading-out-parameters
description: When testing fallible out-parameter APIs, verify return status with ASSERT_TRUE or EXPECT_TRUE before reading outputs and assert expected out-parameter values
rubric: testing
severity: should_fix
---

**Rule.** When calling fallible functions or public C APIs that populate
out-parameters (such as FPDFPageObj_GetFillColor, FPDFPageObj_GetMatrix,
FPDFPage_GetMediaBox, or CFXJSE_FormCalcContext::IsIsoDateFormat), always verify
the boolean return status (using ASSERT_TRUE() or EXPECT_TRUE()) before
inspecting or asserting against populated output variables; never invoke
fallible APIs as bare statements. Additionally, upon successful return, always
assert that the out-parameters contain their expected values rather than
asserting only the success status.

**Why.** If a fallible API fails, out-parameters are not populated and retain
uninitialized or stale memory; verifying the return value before reading outputs
prevents reading garbage data and masks unexpected failures. Conversely,
asserting only the boolean return value without checking the populated
out-parameters leaves output correctness untested, allowing silent regressions
where a function reports success but fails to assign the out-parameters
correctly.

## Examples

Bad:

```cpp
// Missing return value check before reading out-parameter:
FS_MATRIX matrix;
FPDFPageObj_GetMatrix(form_object, &matrix);
EXPECT_FLOAT_EQ(1.0f, matrix.a);

// Verifying return status alone without asserting out-parameter values:
int year, month, day;
EXPECT_TRUE(CFXJSE_FormCalcContext::IsIsoDateFormat("2023-06-24", &year,
                                                    &month, &day));
```

Good:

```cpp
// Verify return value before inspecting out-parameters:
FS_MATRIX matrix;
ASSERT_TRUE(FPDFPageObj_GetMatrix(form_object, &matrix));
EXPECT_FLOAT_EQ(1.0f, matrix.a);

// Verify both return status and populated out-parameter values:
int year, month, day;
EXPECT_TRUE(CFXJSE_FormCalcContext::IsIsoDateFormat("2023-06-24", &year,
                                                    &month, &day));
EXPECT_EQ(2023, year);
EXPECT_EQ(6, month);
EXPECT_EQ(24, day);
```
