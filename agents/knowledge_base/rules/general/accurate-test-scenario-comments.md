---
name: pdfium/accurate-test-scenario-comments
description: When adding, copying, or adapting test cases with explanatory comments, ensure inline comments accurately describe the tested scenario and referenced variable identifiers
rubric: readability
severity: nit
---

**Rule.** When adding, modifying, copying, or adapting test cases, ensure inline
explanatory comments accurately describe the specific scenario, inputs, and
conditions being tested, and update all referenced variable or object
identifiers (e.g., in backticks). Do not leave stale, copy-pasted scenario
descriptions or mismatched identifier names leftover from adjacent test blocks.

**Why.** Inaccurate, copy-pasted, or stale comments mislead readers and
maintainers about which object is being verified and what condition is being
tested, increasing cognitive overhead and obscuring test coverage gaps.

## Examples

Bad:

```cpp
// Validate failure cases for null parameters.
size_t no_icc_length = 12345;
EXPECT_FALSE(FPDFImageObj_GetIccProfileDataDecoded(
    image_obj_no_icc, page.get(), nullptr, 0, &no_icc_length));

// `empty_text_object` has only 1 character, so `FPDFText_SetPositions()` fails.
ScopedFPDFPageObject one_char_text_object(
    FPDFPageObj_NewTextObj(document(), "Arial", 12.0f));
```

Good:

```cpp
// Validate failure cases for image object without an ICC profile.
size_t no_icc_length = 12345;
EXPECT_FALSE(FPDFImageObj_GetIccProfileDataDecoded(
    image_obj_no_icc, page.get(), nullptr, 0, &no_icc_length));

// `one_char_text_object` has only 1 character, so `FPDFText_SetPositions()` fails.
ScopedFPDFPageObject one_char_text_object(
    FPDFPageObj_NewTextObj(document(), "Arial", 12.0f));
```
