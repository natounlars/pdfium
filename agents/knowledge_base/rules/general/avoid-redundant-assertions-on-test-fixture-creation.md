---
name: pdfium/avoid-redundant-assertions-on-test-fixture-creation
description: In unit and embedder tests, avoid adding redundant assertions verifying basic properties or dimensions passed into standard creation helpers during test setup
rubric: readability
severity: nit
---

**Rule.** In unit and embedder tests, do not add redundant assertions verifying
basic properties or dimensions (such as width, height, or format) passed
directly into standard factory functions or constructors (e.g.,
FPDFBitmap_Create()) during test fixture setup. Omit trivial setup assertions
unless the test case is specifically validating the creation API itself.

**Why.** Standard factory and creation helpers reliably construct objects with
the requested arguments. Asserting trivial constructor or factory parameters
during test setup creates unnecessary boilerplate noise without adding
meaningful test coverage for the scenario under test.

## Examples

Bad:

```cpp
ScopedFPDFBitmap bitmap(FPDFBitmap_Create(kBitmapWidth, kBitmapHeight, 0));
FPDFBitmap_FillRect(bitmap.get(), 0, 0, kBitmapWidth, kBitmapHeight, 0x00000000);
EXPECT_EQ(kBitmapWidth, FPDFBitmap_GetWidth(bitmap.get()));
EXPECT_EQ(kBitmapHeight, FPDFBitmap_GetHeight(bitmap.get()));
```

Good:

```cpp
ScopedFPDFBitmap bitmap(FPDFBitmap_Create(kBitmapWidth, kBitmapHeight, 0));
FPDFBitmap_FillRect(bitmap.get(), 0, 0, kBitmapWidth, kBitmapHeight, 0x00000000);
```
