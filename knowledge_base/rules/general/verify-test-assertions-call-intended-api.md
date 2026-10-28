---
name: pdfium/verify-test-assertions-call-intended-api
description: When writing test assertion blocks for a specific function or API, verify that all assertions invoke the intended API rather than calling counterpart or copy-pasted functions
rubric: correctness
severity: should_fix
---

**Rule.** When writing test blocks (such as negative parameter validation or
getter/setter test cases for a specific API), verify that every assertion
invokes the intended function under test. Do not accidentally call a counterpart
API (such as calling a setter instead of a getter) due to copy-pasting assertion
blocks.

**Why.** Copy-pasting assertion lines between related or counterpart APIs can
easily introduce calls to the wrong function. This creates misleading assertions
that fail to validate the intended function's parameters and behavior.

## Examples

Bad:

```cpp
// Negative testing for FPDFPageObj_GetIsActive.
EXPECT_FALSE(FPDFPageObj_GetIsActive(page_obj, nullptr));
EXPECT_FALSE(FPDFPageObj_GetIsActive(nullptr, &page_obj_is_active));
EXPECT_FALSE(FPDFPageObj_SetIsActive(nullptr, /*active=*/false));
```

Good:

```cpp
// Negative testing for FPDFPageObj_GetIsActive.
EXPECT_FALSE(FPDFPageObj_GetIsActive(page_obj, nullptr));
EXPECT_FALSE(FPDFPageObj_GetIsActive(nullptr, &page_obj_is_active));
EXPECT_FALSE(FPDFPageObj_GetIsActive(nullptr, nullptr));
```
