---
name: pdfium/pass-span-by-value
description: Pass and copy lightweight view types like pdfium::span and std::string_view by value rather than by reference or with redundant std::move
rubric: readability
severity: should_fix
---

**Rule.** Pass `pdfium::span`, `std::string_view`, and other lightweight,
non-owning view types by value rather than by reference (`const span<T>&` or
`span<T>&`), and copy or assign them directly without `std::move()`. Mutating
elements within the underlying buffer is supported directly by passing
`pdfium::span<T>` by value; reserve reference parameters strictly for cases
where the callee must rebind or reassign the caller's span variable.

**Why.** `pdfium::span` and `std::string_view` are lightweight, non-owning views
consisting of only a pointer and a length/size, designed to be passed and copied
cheaply in registers. Passing them by reference adds unnecessary pointer
indirection without performance or safety benefits, while wrapping them in
`std::move()` adds visual clutter and misleadingly implies resource transfer or
source invalidation.

## Examples

Bad:

```cpp
// Bad: Passing span by reference adds unnecessary indirection.
static size_t StripLanguageCodes(pdfium::span<wchar_t>& s, size_t n) {
  // ...
}

// Bad: Redundant std::move on lightweight view types.
row_prev2_saved = std::move(row_prev1_saved);
pdfium::span<const uint8_t> span_copy = std::move(input_span);
ProcessData(std::move(span_copy));
```

Good:

```cpp
// Good: Pass span by value; buffer elements remain mutable through the view.
static size_t StripLanguageCodes(pdfium::span<wchar_t> s, size_t n) {
  // ...
}

// Good: Direct copy assignment and pass-by-value for span views.
row_prev2_saved = row_prev1_saved;
pdfium::span<const uint8_t> span_copy = input_span;
ProcessData(span_copy);
```
