---
name: pdfium/embeddertest-use-hashbitmap-for-bitmap-checksums
description: When computing or comparing bitmap checksums in EmbedderTest fixtures, use EmbedderTest::HashBitmap or CompareBitmap instead of custom hashing functions
rubric: readability
severity: should_fix
---

**Rule.** In EmbedderTest test cases, use EmbedderTest::HashBitmap() (or
CompareBitmap() / CompareBitmapWithExpectationSuffix()) to compute or compare
rendered page bitmap hashes instead of defining custom checksum functions or
open-coding bitmap buffer hashing.

**Why.** EmbedderTest provides built-in fixture helpers that correctly compute
MD5 hashes across rendered bitmap buffers while properly handling row stride,
width, height, and padding. Reusing these helpers avoids redundant ad-hoc
checksum code and prevents stride or padding calculation bugs in tests.

## Examples

Bad:

```cpp
// Bad: Defining an ad-hoc bitmap hashing helper in an embedder test.
static std::string ComputeBitmapChecksum(FPDF_BITMAP bitmap) {
  int width = FPDFBitmap_GetWidth(bitmap);
  int height = FPDFBitmap_GetHeight(bitmap);
  int stride = FPDFBitmap_GetStride(bitmap);
  const uint8_t* buffer = static_cast<const uint8_t*>(FPDFBitmap_GetBuffer(bitmap));
  uint32_t checksum = 0;
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width * 4; ++x) {
      checksum += buffer[y * stride + x];
    }
  }
  return base::StringPrintf("%08x", checksum);
}

std::string checksum = ComputeBitmapChecksum(bitmap.get());
```

Good:

```cpp
// Good: Using the standard EmbedderTest fixture helper.
std::string checksum = HashBitmap(bitmap.get());
```
