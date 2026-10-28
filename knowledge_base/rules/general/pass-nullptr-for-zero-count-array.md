---
name: pdfium/pass-nullptr-for-zero-count-array
description: When calling or testing C-style buffer APIs with zero count, pass nullptr and 0 directly and avoid tautological container assertions
rubric: readability
severity: should_fix
---

**Rule.** When calling functions or C-style APIs (such as `FPDF*` buffer
queries) that accept a pointer and element count or buffer size with a zero
count, pass `nullptr` and `0` directly instead of declaring dummy local arrays
or empty containers (e.g., `std::vector` or `DataVector`) just to call `.data()`
and `.size()`. In tests verifying C-style buffer APIs, do not assert client
container state (such as `vec.empty()` or `vec.size()`) after passing raw buffer
pointers, as C APIs cannot modify client container dimensions; verify the API
return value and output parameters (initialized with distinct non-zero
sentinels) instead.

**Why.** Passing `nullptr` and `0` directly clearly communicates the intent to
pass a null or zero-sized buffer without allocating memory or executing dead
initialization code. Declaring dummy arrays or empty containers adds boilerplate
and misleads readers into thinking the elements are used. Furthermore, C APIs
operate on raw pointers (`void*`, `uint8_t*`) and have no access to C++
container metadata, making post-call container assertions tautological checks of
local test setup rather than API behavior.

## Examples

Bad:

```cpp
// Bad: Creating empty container for zero-length buffer and checking container metadata.
unsigned long icc_length = 0;
std::vector<uint8_t> icc_data(icc_length);
EXPECT_FALSE(FPDFImageObj_GetIccProfileDataRaw(
    image_obj, page.get(), icc_data.data(), icc_data.size(), &icc_length));
EXPECT_TRUE(icc_data.empty());

// Bad: Creating dummy array or container just to pass zero count.
int dummy_array[] = {0};
ProcessItems(dummy_array, 0);
```

Good:

```cpp
// Good: Pass nullptr and 0 directly; verify failure via return value and sentinel out-param.
size_t icc_length = 12345;
EXPECT_FALSE(FPDFImageObj_GetIccProfileDataDecoded(
    image_obj, page.get(), nullptr, 0, &icc_length));
EXPECT_EQ(12345u, icc_length);

// Good: Pass nullptr and 0 directly without dummy containers.
ProcessItems(nullptr, 0);
```
