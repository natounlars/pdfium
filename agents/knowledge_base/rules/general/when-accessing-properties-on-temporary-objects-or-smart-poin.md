---
name: pdfium/when-accessing-properties-on-temporary-objects-or-smart-poin
description: When accessing properties on temporary objects or smart pointers returned by value, store small structs by value rather than binding const references to avoid dangling
rubric: safety
severity: nit
---

**Rule.** Store small, cheap-to-copy value types (such as FX_RECT,
CFX_FloatRect, CFX_PointF, CFX_SizeF, or CFX_Matrix) by value in local variables
rather than binding a const reference (const T& or const auto&) when retrieving
them from temporary objects, chained accessors, or smart pointers returned by
value. In C++, binding a reference to a member or method result of a temporary
object does not extend the temporary object's lifetime, leaving the reference
dangling once the full-expression ends.

**Why.** Binding a const reference to a subobject or method result of a
temporary object or smart pointer (such as RetainPtr<T>) leaves the reference
dangling after the statement completes. Storing small, trivial, or lightweight
value types by value eliminates this memory safety hazard with negligible
copying cost.

## Examples

Bad:

```cpp
// Chaining member access on a temporary RetainPtr<CPDF_Font> leaves font_bbox dangling.
const FX_RECT& font_bbox = charinfo.text_object()->GetFont()->GetFontBBox();
if (font_bbox.top > font_bbox.bottom) {
  ascent = std::min(ascent, font_bbox.top);
}
```

Good:

```cpp
// Storing small value types by value avoids dangling references to temporaries.
FX_RECT font_bbox = charinfo.text_object()->GetFont()->GetFontBBox();
if (font_bbox.top > font_bbox.bottom) {
  ascent = std::min(ascent, font_bbox.top);
}
```
