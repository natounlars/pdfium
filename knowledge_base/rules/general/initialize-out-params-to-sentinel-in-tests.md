---
name: pdfium/initialize-out-params-to-sentinel-in-tests
description: In tests, initialize out-parameters and output buffers with non-zero sentinels to verify failure non-modification, undersized buffer bounds, or zero/empty population
rubric: testing
severity: should_fix
---

**Rule.** In unit and embedder tests verifying functions with out-parameters or
caller-allocated output buffers, initialize variables with distinct non-zero
sentinels (such as 12345 or non-matching values) and pre-fill output buffers
with sentinel patterns (such as via std::ranges::fill() or std::vector(size,
kPattern)). When testing failure paths, error conditions, or undersized buffers,
assert that storage remains unmodified (e.g. using testing::Each() or
std::ranges::all_of()), and test undersized buffers against valid non-empty
objects to verify that the required size is correctly returned. When testing
success paths expecting zero, default values, empty strings, or NUL terminators,
sentinel initialization proves that the API actively populated the output rather
than relying on default zeroed storage.

**Why.** Zero-initialized or default-initialized storage cannot distinguish
between an API actively writing zeros/NUL bytes on success versus leaving memory
unwritten. Similarly, on failure or undersized buffer paths, zero initialization
cannot prove that the API left storage untouched rather than erroneously
clearing or truncating it. Testing undersized buffer paths against empty objects
also fails to verify whether the API accurately calculates the required buffer
length for real content.

## Examples

Bad:

```cpp
// Flawed failure/undersized check: 0-init cannot verify non-modification.
size_t icc_length = 0;
EXPECT_FALSE(FPDFImageObj_GetIccProfileDataDecoded(
    nullptr, page.get(), nullptr, 0, &icc_length));
EXPECT_EQ(0u, icc_length);

// Flawed success check: zero-initialized buffer masks missing NUL-termination.
std::vector<FPDF_WCHAR> buf(128);
EXPECT_EQ(2u, FPDFAttachment_GetAttachmentDesc(attachment, buf.data(), buf.size()));
EXPECT_EQ(L"", GetPlatformWString(buf.data()));
```

Good:

```cpp
// Sentinel scalar and filled buffer verify untouched memory on failure/undersized buffer:
size_t icc_length = 12345;
EXPECT_FALSE(FPDFImageObj_GetIccProfileDataDecoded(
    nullptr, page.get(), nullptr, 0, &icc_length));
EXPECT_EQ(12345u, icc_length);

constexpr FPDF_WCHAR kPattern = 0xDEAD;
std::vector<FPDF_WCHAR> undersized_buf(3, kPattern);
EXPECT_EQ(2u * std::size(kExpected),
          FPDFAttachment_GetDescription(valid_attachment, undersized_buf.data(), 3));
EXPECT_THAT(undersized_buf, testing::Each(kPattern));

// Pre-fill buffer with sentinel data to verify NUL terminator is actively written:
std::vector<FPDF_WCHAR> buf(128);
std::ranges::fill(buf, 'x');
EXPECT_EQ(2u, FPDFAttachment_GetAttachmentDesc(attachment, buf.data(), buf.size()));
EXPECT_EQ(L"", GetPlatformWString(buf.data()));
```
