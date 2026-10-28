---
name: pdfium/compare-byte-slices-directly-against-string-bytes
description: When comparing Rust byte slices or Option<&[u8]> against string slices or literals, compare byte slices directly via .as_bytes() instead of decoding UTF-8
rubric: readability
severity: nit
---

**Rule.** In Rust code, when comparing an Option<&[u8]> or byte slice (&[u8])
against a target string (&str) or string literal for equality, compare the byte
representation directly via opt == Some(target.as_bytes()) or slice ==
target.as_bytes(). Do not unpack the option or slice and perform runtime UTF-8
decoding via core::str::from_utf8() or nested if let Some / if let Ok pattern
matching.

**Why.** Comparing byte slices directly via target.as_bytes() avoids unnecessary
runtime UTF-8 validation overhead from core::str::from_utf8(). Furthermore,
comparing Option<&[u8]> directly against Some(...) is concise and idiomatic in
Rust, eliminating nested branching.

## Examples

Bad:

```cpp
if let Some(name_bytes) = cff.font.string(*sid) {
    if let Ok(name_str) = core::str::from_utf8(name_bytes) {
        return name_str == name;
    }
}
false
```

Good:

```cpp
cff.font.string(*sid) == Some(name.as_bytes())
```
