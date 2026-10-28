---
name: pdfium/avoid-inline-comments-in-test-data-buffers
description: When defining multi-line test data buffers or string literals in tests, describe data layout in preceding comments rather than repetitive inline annotations
rubric: readability
severity: nit
---

**Rule.** When constructing multi-line test data buffers, byte arrays, or raw
string literals in tests, place explanations of the data structure, offsets, and
expected test behavior in a preceding block comment above the declaration rather
than appending repetitive inline comments to individual data lines.

**Why.** Placing structural context and expected test behavior in a preceding
comment keeps test data clean, readable, and easy to copy or reformat, while
avoiding repetitive line-by-line inline comment clutter inside raw string or
byte literals.

## Examples

Bad:

```cpp
// Traditional XRef table: start_objnum = kMaxObjectNumber, count = 2.
const unsigned char kData[] =
    "%PDF-1.0\n"          // offset 0 (9 bytes)
    "xref\n"              // offset 9  <-- startxref points here
    "0 1\n"
    "0000000000 65535 f\r\n"
    "25165824 2\n"
    "0000000001 00000 n\r\n"   // obj 25165824 (== kMaxObjectNumber): kept
    "0000000002 00000 n\r\n"   // obj 25165825 (> kMaxObjectNumber): skipped
    "trailer\n";
```

Good:

```cpp
// Traditional XRef table: start_objnum = kMaxObjectNumber, count = 2.
// The second entry has obj_num = kMaxObjectNumber + 1 and should be skipped.
const unsigned char kData[] =
    "%PDF-1.0\n"
    "xref\n"
    "0 1\n"
    "0000000000 65535 f\r\n"
    "25165824 2\n"
    "0000000001 00000 n\r\n"
    "0000000002 00000 n\r\n"
    "trailer\n";
```
