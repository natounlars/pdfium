---
name: pdfium/avoid-size-or-capacity-names-for-span-accessors
description: When defining accessor methods that return a span over a buffer, use descriptive names like capacity_span() instead of scalar method names like capacity() or size()
rubric: readability
severity: should_fix
---

**Rule.** Do not reuse standard container scalar size or capacity method names
(such as capacity(), size(), or length()) for accessor functions that return a
pdfium::span. Use descriptive names that make the span return type explicit,
such as capacity_span(), alloc_span(), or span().

**Why.** In standard C++ containers (such as std::string and std::vector),
capacity() and size() return a numeric scalar size_t. Reusing these standard
method names for accessors that return a buffer span causes confusion for
callers expecting a scalar count.

## Examples

Bad:

```cpp
// BAD: capacity() sounds like a scalar size_t getter, but returns a span view.
pdfium::span<CharType> capacity() {
  return pdfium::span(string_, alloc_length_ + 1);
}
pdfium::span<const CharType> capacity() const {
  return pdfium::span(string_, alloc_length_ + 1);
}
```

Good:

```cpp
// GOOD: Explicitly suffix or name accessors returning a span.
pdfium::span<CharType> capacity_span() {
  return pdfium::span(string_, alloc_length_ + 1);
}
pdfium::span<const CharType> capacity_span() const {
  return pdfium::span(string_, alloc_length_ + 1);
}
```
