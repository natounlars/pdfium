---
name: pdfium/preserve-null-checks-when-delegating-to-member-pointers
description: When implementing or refactoring methods that delegate to member pointers, preserve null checks before dereferencing nullable or lazily-initialized members
rubric: correctness
severity: blocking
---

**Rule.** When refactoring or implementing methods that delegate work to an
underlying member object, ensure null checks on nullable or lazily-initialized
member pointers are preserved before dereferencing them. Return an appropriate
fallback value (such as std::nullopt, nullptr, false, or 0) or early-return when
the member is null.

**Why.** Wrapper and container classes often hold nullable or
lazily-instantiated member pointers. Omitting null guards when delegating calls
directly to member pointers causes null pointer dereferences and crashes
whenever the member is uninitialized or null.

## Examples

Bad:

```cpp
std::optional<FX_RECT> CFX_Font::GetGlyphBBox(uint32_t glyph_index) {
  // Bug: face_ can be null, causing a null pointer dereference.
  return face_->GetFontGlyphBBox(glyph_index);
}
```

Good:

```cpp
std::optional<FX_RECT> CFX_Font::GetGlyphBBox(uint32_t glyph_index) {
  if (!face_) {
    return std::nullopt;
  }
  return face_->GetFontGlyphBBox(glyph_index);
}
```
