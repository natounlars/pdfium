---
name: pdfium/check-length-before-matching-enclosing-delimiters
description: When checking whether a string or view is enclosed in matching quotes or delimiter pairs, verify length >= 2 before matching Front() and Back()
rubric: correctness
severity: blocking
---

**Rule.** When checking whether a string, string view, or span is enclosed in
matching quotes or delimiter pairs (such as `\"...\"`, `'...'`, or `(...)`) by
inspecting its first and last elements, verify that its length is at least 2
before evaluating Front() and Back(). Do not rely solely on `front == quote &&
back == quote`, as single-character inputs return the same character for both
ends and falsely match.

**Why.** For a 1-character string (such as a single quote `\"`), both Front()
and Back() return that single character, causing a naive matching-pair check to
evaluate to true. This leads to invalid parsing and causes unsigned underflow or
out-of-bounds slicing when evaluating length - 2 in Substr(1, length - 2).

## Examples

Bad:

```cpp
// Bad: Single quote strings (e.g. "\"") match both Front() and Back(),
// causing misparsing and underflow on GetLength() - 2.
std::optional<WideStringView> ParseCSSString(WideStringView value) {
  wchar_t first = value.Front();
  wchar_t last = value.Back();
  if ((first == '\"' && last == '\"') || (first == '\'' && last == '\'')) {
    value = value.Substr(1, value.GetLength() - 2);
  }
  return value.IsEmpty() ? std::nullopt : std::make_optional(value);
}
```

Good:

```cpp
// Good: Guard with length >= 2 before checking matching enclosing delimiters.
std::optional<WideStringView> ParseCSSString(WideStringView value) {
  if (value.GetLength() >= 2) {
    wchar_t first = value.Front();
    wchar_t last = value.Back();
    if ((first == '\"' && last == '\"') || (first == '\'' && last == '\'')) {
      value = value.Substr(1, value.GetLength() - 2);
    }
  }
  return value.IsEmpty() ? std::nullopt : std::make_optional(value);
}
```
