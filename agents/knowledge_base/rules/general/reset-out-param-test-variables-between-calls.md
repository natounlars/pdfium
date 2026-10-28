---
name: pdfium/reset-out-param-test-variables-between-calls
description: When testing functions with out-parameters across sequential calls in tests, reset output variables between calls or use distinct variables
rubric: testing
severity: should_fix
---

**Rule.** In unit and embedder tests verifying functions with out-parameters
across sequential calls, reset or reinitialize the output variable between calls
(or declare distinct output variables for each call). Never reuse an output
variable that already holds the expected result without resetting it first.

**Why.** If an output variable already contains the expected value from a
preceding call or setup step, subsequent assertions pass vacuously even if the
API under test fails to write to the out-parameter or leaves it unmodified.

## Examples

Bad:

```cpp
// First call populates icc_length with 525u.
EXPECT_TRUE(FPDFImageObj_GetIccProfileDataDecoded(image_obj, page.get(), buffer, sizeof(buffer), &icc_length));
EXPECT_EQ(525u, icc_length);

// Second call reuses icc_length without resetting it, risking a vacuous pass.
EXPECT_TRUE(FPDFImageObj_GetIccProfileDataDecoded(image_obj, page.get(), icc_data.data(), icc_data.size(), &icc_length));
EXPECT_EQ(525u, icc_length);
```

Good:

```cpp
// First call populates icc_length with 525u.
EXPECT_TRUE(FPDFImageObj_GetIccProfileDataDecoded(image_obj, page.get(), buffer, sizeof(buffer), &icc_length));
EXPECT_EQ(525u, icc_length);

// Reset output variable before subsequent call to confirm the API writes to it.
icc_length = 0;
EXPECT_TRUE(FPDFImageObj_GetIccProfileDataDecoded(image_obj, page.get(), icc_data.data(), icc_data.size(), &icc_length));
EXPECT_EQ(525u, icc_length);
```
