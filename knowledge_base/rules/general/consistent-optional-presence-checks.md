---
name: pdfium/consistent-optional-presence-checks
description: When checking whether a std::optional contains a value, explicitly call .has_value() instead of relying on implicit boolean conversion
rubric: readability
severity: should_fix
---

**Rule.** When checking whether a `std::optional` instance contains a value,
explicitly call `.has_value()` (or `!opt.has_value()`) rather than relying on
implicit boolean conversions like `if (opt)` or `if (!opt)`. Always use
`.has_value()` consistently across all presence checks in a function instead of
mixing explicit method calls and implicit truthiness evaluation.

**Why.** Explicit `.has_value()` calls make optional presence checks unambiguous
and readily distinguishable from boolean evaluations or pointer null-checks,
preventing confusion and maintaining uniform style across the codebase.

## Examples

Bad:

```cpp
// Implicit boolean conversion:
std::optional<uint8_t> start_char = SkipSpacesAndComments();
if (!start_char) {
  return ByteStringView();
}

// Inconsistent presence checks in the same scope:
if (vector.has_value()) {
  CRYPT_SHA256Update(&sha, vector.value());
}
if (vector) {
  round_size += 48;
}
```

Good:

```cpp
// Explicit .has_value() check:
std::optional<uint8_t> start_char = SkipSpacesAndComments();
if (!start_char.has_value()) {
  return ByteStringView();
}

// Consistent .has_value() checks:
if (vector.has_value()) {
  CRYPT_SHA256Update(&sha, vector.value());
}
if (vector.has_value()) {
  round_size += 48;
}
```
