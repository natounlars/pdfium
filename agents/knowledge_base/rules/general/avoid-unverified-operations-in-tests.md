---
name: pdfium/avoid-unverified-operations-in-tests
description: In unit and embedder tests, avoid calling unverified operations like FPDF_SaveAsCopy unless the test actively inspects or asserts the resulting output
rubric: readability
severity: should_fix
---

**Rule.** In unit and embedder tests, do not invoke superfluous or trailing
operations (such as saving or serializing a document via `FPDF_SaveAsCopy()`)
unless the test actively inspects or asserts expectations on the result of that
operation. Keep test cases focused strictly on the operations whose state
changes or outputs are verified.

**Why.** Invoking uninspected operations or trailing serialization calls in
tests obscures the test's intent, creates confusion about which component or
behavior is being validated, and adds unnecessary execution overhead.

## Examples

Bad:

```cpp
EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
EXPECT_EQ(0u, fields->size());
EXPECT_TRUE(FPDF_SaveAsCopy(document(), this, 0));
```

Good:

```cpp
EXPECT_EQ(FLATTEN_SUCCESS, FPDFPage_Flatten(page.get(), FLAT_PRINT));
EXPECT_EQ(0u, fields->size());
```
