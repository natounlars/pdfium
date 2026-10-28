---
name: pdfium/naming-expected-bitmap-checksum-in-tests
description: When defining expected bitmap or buffer hash digests in tests, name constants and variables using checksum rather than algorithm-specific names like md5
rubric: readability
severity: nit
---

**Rule.** In embedder, rendering, and unit tests, name variables, constants, and
helper functions representing expected bitmap rendering or buffer hash digests
using `checksum` (such as `checksum`, `kChecksum`, `k<Description>Checksum`, or
`<Description>Checksum()`) rather than naming them after specific hashing
algorithms such as `md5`, `kMd5`, `sha1`, or `kMd5sum`. Adhere to this
`*Checksum` naming scheme across all test comparison helpers (such as
`CompareBitmap()`, `CompareBitmapWithExpectationSuffix()`,
`VerifySavedDocument()`, `HashBitmap()`, and `GenerateMD5Base16()`).

**Why.** PDFium's test framework helpers (such as `CompareBitmap` and
`VerifySavedDocument`) verify rendered output against hash digests. Using
consistent `kChecksum` / `checksum` naming aligns with project conventions
across embedder and unit tests and decouples test expectation identifiers from
the underlying hashing algorithm.

## Examples

Bad:

```cpp
// Bad: Couples constant and variable names to MD5 algorithm in embedder and unit tests.
static constexpr char kMd5[] = "84d31d11b76845423a2cfc1879c0fbb9";
CompareBitmap(page_bitmap.get(), 612, 792, kMd5);

const char* md5 = []() {
  return "161523e196eb5341604cd73e12c97922";
}();
CompareBitmap(page_bitmap.get(), 612, 792, md5);

constexpr char kImageMd5[] = "cb3637934bb3b95a6e4ae1ea9eb9e56e";
EXPECT_EQ(kImageMd5, GenerateMD5Base16(buf));
```

Good:

```cpp
// Good: Uses standard 'checksum' / 'kChecksum' naming across tests and helpers.
static constexpr char kChecksum[] = "84d31d11b76845423a2cfc1879c0fbb9";
CompareBitmap(page_bitmap.get(), 612, 792, kChecksum);

const char* checksum = []() {
  return "161523e196eb5341604cd73e12c97922";
}();
CompareBitmap(page_bitmap.get(), 612, 792, checksum);

constexpr char kImageChecksum[] = "cb3637934bb3b95a6e4ae1ea9eb9e56e";
EXPECT_EQ(kImageChecksum, GenerateMD5Base16(buf));
```
