---
name: pdfium/fpdfsdk/test-null-pointer-combinations-in-c-api
description: When testing public FPDF C APIs, verify valid usage, out-of-bounds indices, boundary buffers, and all null-pointer combinations in embedder tests
rubric: testing
severity: should_fix
---

**Rule.** When introducing or testing public C API functions (`FPDF_*` in
`public/` and `fpdfsdk/`), add embedder tests in `fpdfsdk/*_embeddertest.cpp`
covering both valid usage (happy paths) and invalid or boundary conditions.
Verify that functions safely reject invalid inputs (such as `nullptr` handles,
null output pointers, empty strings, and invalid enums) and return documented
error sentinels (e.g. `nullptr`, `0`, or `false`). For functions accepting
multiple pointer arguments, test all `nullptr` combinations—verifying both
individual null arguments and all-null arguments simultaneously. For indexed
getters or APIs with minimum count constraints, test boundary and out-of-bounds
indices (e.g. index equal to count or large indices, 0-element and 1-element
objects). For buffer/count APIs, test boundary combinations including non-null
pointers with zero count and undersized buffers (verifying that the required
size is returned and buffer contents remain unmodified). In mutating scenarios,
execute negative checks before mutating objects, and group invalid-argument
checks in dedicated bad-parameter tests.

**Why.** Public C APIs form PDFium's contract with external embedders and must
safely validate all incoming handles, pointer arguments, boundary conditions,
and invalid inputs without crashing or returning uninitialized memory.
Incomplete negative tests that omit simultaneous null checks,
boundary/out-of-bounds indices, or undersized buffer tests can miss null-pointer
dereferences, memory corruption, unhandled branches, or regressions.
Additionally, testing negative cases before object mutation ensures mutated
state does not mask parameter validation failures.

## Examples

Bad:

```cpp
// 1. Incomplete null combinations (omits all-nullptr) and tested after mutating:
ASSERT_TRUE(FPDFFormObj_RemoveObject(form_obj, image_obj));
ASSERT_FALSE(FPDFFormObj_RemoveObject(nullptr, image_obj));
ASSERT_FALSE(FPDFFormObj_RemoveObject(form_obj, nullptr));

// 2. Testing only valid handles and in-bounds indices without out-of-bounds checks:
TEST_F(FPDFSysFontInfoEmbedderTest, DefaultTTFMap) {
  const size_t count = FPDF_GetDefaultTTFMapCount();
  for (size_t i = 0; i < count; ++i) {
    ASSERT_TRUE(FPDF_GetDefaultTTFMapEntry(i));
  }
}

// 3. Missing undersized buffer test for two-pass buffer-filling API:
EXPECT_EQ(426u, FPDFAttachment_GetDescription(attachment, buf.data(), buf.size()));
```

Good:

```cpp
// 1. Complete null pointer testing before mutating objects:
ASSERT_FALSE(FPDFFormObj_RemoveObject(nullptr, image_obj));
ASSERT_FALSE(FPDFFormObj_RemoveObject(form_obj, nullptr));
ASSERT_FALSE(FPDFFormObj_RemoveObject(nullptr, nullptr));
ASSERT_TRUE(FPDFFormObj_RemoveObject(form_obj, image_obj));

// 2. Testing valid functionality along with boundary and out-of-bounds indices:
const size_t count = FPDF_GetDefaultTTFMapCount();
EXPECT_FALSE(FPDF_GetDefaultTTFMapEntry(count));
EXPECT_FALSE(FPDF_GetDefaultTTFMapEntry(9999));

// 3. Dedicated bad-parameter test covering zero count and undersized buffers:
TEST_F(FPDFEditEmbedderTest, BadParams) {
  constexpr uint32_t kPlaceholder = 0;
  EXPECT_FALSE(FPDFText_SetCharcodes(page_object, &kPlaceholder, 0));
  std::vector<FPDF_WCHAR> small_buf(2);
  EXPECT_EQ(426u, FPDFAttachment_GetDescription(long_desc, small_buf.data(), small_buf.size()));
}
```
