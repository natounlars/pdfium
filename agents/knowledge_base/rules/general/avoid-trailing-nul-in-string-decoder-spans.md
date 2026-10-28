---
name: pdfium/avoid-trailing-nul-in-string-decoder-spans
description: When passing byte spans or views to span-based string decoders like WideString::FromUTF16LE or FromUTF8, omit trailing NUL terminator bytes
rubric: correctness
severity: should_fix
---

**Rule.** Do not include trailing NUL terminator bytes in spans or string views
passed to span-based string decoders (such as WideString::FromUTF16LE,
WideString::FromUTF8, or WideString::FromLatin1) unless an embedded NUL
character is explicitly required. Span-based decoders process the full span
extent, so trailing null bytes become embedded characters in the resulting
string.

**Why.** Span-based string decoders convert the entire span length rather than
stopping at null characters. Including trailing NUL terminators causes the
decoded WideString or ByteString to contain embedded NUL characters and have an
inflated length, breaking string equality comparisons, concatenation, and length
checks.

## Examples

Bad:

```cpp
struct Variant {
  const char* m_pFaceName;
  pdfium::span<const char> m_pVariantName;
};

// Bad: Includes UTF-16LE trailing NUL bytes in the span.
constexpr Variant kVariantNames[] = {
    {"DFKai-SB", pdfium::make_span("\x19\x6A\x77\x69\xD4\x9A\x00\x00")},
};
```

Good:

```cpp
struct Variant {
  const char* m_pFaceName;
  pdfium::span<const char> m_pVariantName;
};

// Good: Span contains only encoded character bytes without trailing NUL.
constexpr Variant kVariantNames[] = {
    {"DFKai-SB", pdfium::make_span("\x19\x6A\x77\x69\xD4\x9A")},
};
```
