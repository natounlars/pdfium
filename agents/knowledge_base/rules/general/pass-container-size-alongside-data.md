---
name: pdfium/pass-container-size-alongside-data
description: When passing a container buffer to a function accepting pointer and length, pass container.size() alongside container.data() rather than a separate variable
rubric: readability
severity: nit
---

**Rule.** When passing a container buffer (such as `std::vector`, `std::string`,
or `DataVector`) to a function that accepts a buffer pointer and its length or
capacity, pass `container.size()` rather than a separate variable for the size
argument. Do not pass an independent variable or output parameter as the buffer
size when a container instance already manages that buffer.

**Why.** Passing `container.size()` alongside `container.data()` directly
couples the buffer pointer to the container's actual capacity, preventing buffer
length desynchronization or overflow bugs, particularly when the separate length
variable is also used as an in-out parameter.

## Examples

Bad:

```cpp
// Bad: Passing a separate length variable that can get out of sync with container allocation.
std::vector<uint8_t> icc_data(icc_length);
EXPECT_TRUE(FPDFImageObj_GetIccProfileDataRaw(
    image_obj, page.get(), icc_data.data(), icc_length, &icc_length));
```

Good:

```cpp
// Good: Pass container.size() alongside container.data() to guarantee matching buffer bounds.
std::vector<uint8_t> icc_data(icc_length);
EXPECT_TRUE(FPDFImageObj_GetIccProfileDataRaw(
    image_obj, page.get(), icc_data.data(), icc_data.size(), &icc_length));
```
