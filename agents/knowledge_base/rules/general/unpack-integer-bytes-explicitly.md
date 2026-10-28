---
name: pdfium/unpack-integer-bytes-explicitly
description: When converting multi-byte integers into byte sequences or string views, explicitly unpack bytes into an array instead of in-place byte-swapping and reinterpreting integer memory
rubric: readability
severity: nit
---

**Rule.** When converting a multi-byte integer into a byte sequence (such as for
span or ByteStringView APIs), explicitly unpack its bytes into a local byte
array or buffer (e.g., uint8_t sequence[2]). Do not perform in-place arithmetic
byte-swapping on the integer and take pdfium::byte_span_from_ref() of its
in-memory representation.

**Why.** Reinterpreting the in-memory layout of an integer variable after
in-place arithmetic is fragile, confusing, and implicitly depends on host
endianness and variable storage layout. Explicitly writing bytes into a
fixed-size byte array makes the byte order transparent, self-documenting, and
portable.

## Examples

Bad:

```cpp
if (charcode > 255) {
  charcode = (charcode % 256) * 256 + (charcode / 256);
  charsize = 2;
}
ByteStringView(pdfium::byte_span_from_ref(charcode).first(charsize));
```

Good:

```cpp
uint8_t sequence[2] = {};
const size_t charsize = charcode < 256 ? 1 : 2;
if (charsize == 1) {
  sequence[0] = charcode;
} else {
  sequence[0] = charcode / 256;
  sequence[1] = charcode % 256;
}
ByteStringView(pdfium::span(sequence).first(charsize));
```
