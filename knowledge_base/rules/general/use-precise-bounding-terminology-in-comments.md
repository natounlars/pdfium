---
name: pdfium/use-precise-bounding-terminology-in-comments
description: When writing comments describing operations, transformations, or data representations, use precise terms (like clamped or cached) rather than vague words
rubric: readability
severity: nit
---

**Rule.** When writing documentation or implementation comments, use precise
technical terminology that accurately describes the operation, data sources,
transformations, and representations. Describe specific mechanisms (such as
'clamped' rather than 'sanitized', copying 'cached' or 'precomputed' values
rather than vague 'modifications', and exact bit-field widths rather than
generic 'integers') to clearly convey data flow and invariants.

**Why.** Vague or inaccurate terms (such as 'sanitized', 'modifications', or
generic 'integers') obscure the actual data flow, origin, transformations, and
packed bit layouts. Precise technical terminology ensures comments accurately
reflect implementation behavior and domain invariants.

## Examples

Bad:

```cpp
// Bad: Vague bounding terminology and bit-field descriptions.
// The GetRGB() return value is sanitized to fit into FX_COLORREF, where the
// color components are integers.
std::optional<FX_COLORREF> GetColorRef() const;

// Bad: Vague description of data source and operation.
// Insert modifications into destination buffer.
for (int i = 0; i < pixels; ++i) {
  dest_span[dest_idx + c] = cache_[index + c];
}
```

Good:

```cpp
// Good: Precise bounding term and bit-width description.
// The GetRGB() return value is clamped to fit into FX_COLORREF, where the
// color components are 8-bit fields within an unsigned integer.
std::optional<FX_COLORREF> GetColorRef() const;

// Good: Accurately names the data source and operation.
// Insert cached values into destination buffer.
for (int i = 0; i < pixels; ++i) {
  dest_span[dest_idx + c] = cache_[index + c];
}
```
