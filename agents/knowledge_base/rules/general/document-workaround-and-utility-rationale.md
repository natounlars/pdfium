---
name: pdfium/document-workaround-and-utility-rationale
description: When defining custom utility helpers, workarounds, or local duplicates of shared functions, document in declaration comments why a separate helper is necessary
rubric: readability
severity: nit
---

**Rule.** When introducing custom helper functions, workarounds for missing
library features, or local helpers that parallel existing shared utilities (such
as `span_equals` for missing `pdfium::span` `operator==` or local `constexpr`
helpers like `ToLowerASCII`), document in declaration comments why the separate
implementation is necessary instead of reusing common utilities (e.g., circular
header dependencies, `constexpr` requirements, or missing standard library
support).

**Why.** Documenting why a custom helper or duplicate implementation exists
clarifies non-standard utilities, avoids confusion for readers, protects against
accidental consolidation during refactoring, and facilitates cleanup when
upstream or standard support becomes available.

## Examples

Bad:

```cpp
// Bounds-checked byte-for-byte equality of same-sized spans.
template <typename T, typename U>
bool span_equals(pdfium::span<T> s1, pdfium::span<U> s2);

static constexpr CharType ToLowerASCII(CharType c) {
  return c >= 'A' && c <= 'Z' ? static_cast<CharType>(c + ('a' - 'A')) : c;
}
```

Good:

```cpp
// Bounds-checked byte-for-byte equality of same-sized spans. This is
// helpful because span does not (yet) have an operator==().
template <typename T, typename U>
bool span_equals(pdfium::span<T> s1, pdfium::span<U> s2);

// Need a constexpr version here rather than the non-constexpr versions
// in fx_extension.h.
static constexpr CharType ToLowerASCII(CharType c) {
  return c >= 'A' && c <= 'Z' ? static_cast<CharType>(c + ('a' - 'A')) : c;
}
```
