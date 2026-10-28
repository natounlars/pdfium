---
name: pdfium/use-data-vector-or-byte-spans-for-binary-data
description: When storing, passing, or processing raw bytes or binary payloads, use uint8_t containers, arrays, or spans instead of char or string types
rubric: readability
severity: should_fix
---

**Rule.** Use `uint8_t`-based types, containers, and views (such as `uint8_t[]`,
`DataVector<uint8_t>`, `FixedSizeDataVector<uint8_t>`, `std::vector<uint8_t>`,
or `pdfium::span<const uint8_t>`) rather than `char`, `std::vector<char>`,
`span<char>`, or string types (such as `ByteString`, `ByteStringView`, or
`FPDF_WCHAR[]`) for arrays, buffers, and return values holding raw binary data,
byte streams, decoded payloads, or parsed file format structures. Reserve `char`
and string types for human-readable text, characters, and C-string
representations.

**Why.** Using `char` or textual string types (like `ByteString` or
`FPDF_WCHAR`) for binary payloads obscures byte semantics, creates ambiguity
between character counts and byte lengths (especially when interacting with
byte-oriented C APIs), and risks null-byte truncation or character encoding
confusion. Additionally, `char` has implementation-defined signedness, which can
cause accidental sign-extension bugs during arithmetic or bitwise operations. In
contrast, `uint8_t` explicitly represents unsigned 8-bit octets and ensures
well-defined, portable byte operations.

## Examples

Bad:

```cpp
// Bad: Using char array for raw binary stream buffers
char buffer[12];
if (fxcrt::spanread(buffer, pFile).size() != sizeof(buffer)) {
  return;
}

// Bad: Wrapping binary data in string types
ByteString CFXByteStringHexDecode(const ByteString& bsHex) {
  DataVectorAndBytesConsumed result = HexDecode(bsHex.unsigned_span());
  return ByteString(ByteStringView(result.data));
}

// Bad: Passing wide-character arrays to byte-oriented C APIs
FPDF_WCHAR icc_buffer[128];
EXPECT_FALSE(FPDFImageObj_GetIccProfileDataDecoded(
    nullptr, page.get(), icc_buffer, sizeof(icc_buffer), &icc_length));
```

Good:

```cpp
// Good: Using uint8_t array for raw binary stream buffers
uint8_t buffer[12];
if (fxcrt::spanread(buffer, pFile).size() != sizeof(buffer)) {
  return;
}

// Good: Return dedicated byte containers for binary decoding
DataVector<uint8_t> HexDecode(pdfium::span<const uint8_t> src_span);

// Good: Use byte vectors or spans for raw byte buffers
std::vector<uint8_t> icc_data(icc_length);
EXPECT_FALSE(FPDFImageObj_GetIccProfileDataDecoded(
    nullptr, page.get(), icc_data.data(), icc_data.size(), &icc_length));
```
