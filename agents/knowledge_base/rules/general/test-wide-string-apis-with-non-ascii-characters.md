---
name: pdfium/test-wide-string-apis-with-non-ascii-characters
description: When writing tests for APIs that read or write wide strings or text properties, include non-ASCII characters to verify UTF-16 encoding and buffer sizing
rubric: testing
severity: should_fix
---

**Rule.** When writing unit or embedder tests for APIs that read, write, or
round-trip wide strings or text properties (such as FPDF_WIDESTRING, FPDF_WCHAR
buffers, or WideString), include non-ASCII characters in test strings rather
than ASCII-only literals. Testing non-ASCII characters verifies UTF-16 encoding
and decoding, multi-byte code units, and character-count versus byte-length
buffer sizing.

**Why.** Testing only ASCII characters can conceal bugs in wide string encoding,
decoding, UTF-16 conversions, or buffer length calculations where byte size
differs from character count. Using non-ASCII characters ensures character
encodings and byte lengths are properly handled across setters and getters.

## Examples

Bad:

```cpp
// Testing wide string setter/getter with ASCII-only literal.
static constexpr wchar_t kTestValue[] = L"Carrot";
ScopedFPDFWideString test_value = GetFPDFWideString(kTestValue);
EXPECT_TRUE(FPDFAttachment_SetStringValue(attachment, kKey, test_value.get()));
...
EXPECT_EQ(kTestValue, GetPlatformWString(buf.data()));
```

Good:

```cpp
// Include non-ASCII characters to test multi-byte encoding and buffer sizing.
static constexpr wchar_t kTestValue[] = L"\xFCber";
ScopedFPDFWideString test_value = GetFPDFWideString(kTestValue);
EXPECT_TRUE(FPDFAttachment_SetStringValue(attachment, kKey, test_value.get()));
...
EXPECT_EQ(kTestValue, GetPlatformWString(buf.data()));
```
