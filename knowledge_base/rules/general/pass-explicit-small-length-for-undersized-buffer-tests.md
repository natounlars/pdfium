---
name: pdfium/pass-explicit-small-length-for-undersized-buffer-tests
description: When testing buffer-filling APIs with undersized buffer limits in tests, allocate full-capacity buffers upfront and pass explicit small length arguments instead of resizing containers
rubric: readability
severity: should_fix
---

**Rule.** In unit and embedder tests verifying buffer-filling APIs against
undersized buffer limits or truncation, allocate the test container (such as
std::vector or DataVector) at full capacity upfront. Pass an explicit smaller
length or byte limit (such as 1 or 3) directly to the API to test undersized
behavior, rather than resizing or reallocating the container between test
assertions.

**Why.** Allocating the container at full capacity once and passing explicit
small length literals avoids redundant reallocations, keeps test cases concise,
and ensures the underlying buffer has sufficient physical memory to prevent
out-of-bounds writes if the API mishandles buffer bounds.

## Examples

Bad:

```cpp
// Bad: Resizing the container to test undersized behavior before resizing back to full capacity.
std::vector<FPDF_WCHAR> buf(1);
EXPECT_EQ(2u, FPDFAttachment_GetDescription(desc_absent, buf.data(), buf.size()));
buf.resize(128);
EXPECT_EQ(2u * std::size(kExpectedValue),
          FPDFAttachment_GetDescription(valid_attachment, buf.data(), buf.size()));
```

Good:

```cpp
// Good: Allocate buffer once at full capacity and pass an explicit small length argument to test undersized handling.
std::vector<FPDF_WCHAR> buf(128);
EXPECT_EQ(2u, FPDFAttachment_GetDescription(desc_absent, buf.data(), 3));
EXPECT_EQ(2u * std::size(kExpectedValue),
          FPDFAttachment_GetDescription(valid_attachment, buf.data(), buf.size()));
```
