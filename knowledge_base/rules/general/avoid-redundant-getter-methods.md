---
name: pdfium/avoid-redundant-getter-methods
description: Avoid adding redundant getter methods or forwarding accessors when existing accessors or already-exposed member objects already provide access to the property or data
rubric: readability
severity: should_fix
---

**Rule.** Do not introduce duplicate, alias, or redundant getter/forwarding
methods to a class interface when equivalent accessors (such as `GetWidth()` vs.
`GetPixelWidth()`) already exist or when the underlying property/buffer can be
accessed directly from an already-exposed member object or stream (such as
exposing both `FontStream()` and `FontData()` that returns
`font_stream_->span()`). Reuse existing getters and require callers to invoke
methods directly on exposed member objects instead of inflating the class API
surface.

**Why.** Adding redundant getter methods and forwarding accessors bloats class
interfaces, increases maintenance surface area, introduces unnecessary
forwarding indirection, and causes ambiguity for callers over which canonical
accessor to use.

## Examples

Bad:

```cpp
// Bad: Adding redundant alias/forwarding getters when GetWidth() exists.
class CFX_RenderDevice {
 public:
  int GetWidth() const { return width_; }
  int GetPixelWidth() const { return device_driver_->GetPixelWidth(); }
};

// Bad: Redundant forwarding accessor duplicating font_stream_->span().
class FontCacheEntry {
 public:
  RetainPtr<CFX_ReadOnlyFixedSizeDataVectorStream> FontStream() const {
    return font_stream_;
  }
  pdfium::span<const uint8_t> FontData() const {
    return font_stream_->span();
  }
};
```

Good:

```cpp
// Good: Reuse established accessors without adding redundant aliases.
class CFX_RenderDevice {
 public:
  int GetWidth() const { return width_; }
};
int dpih = pDevice->GetWidth() * 254 / (horz_size * 10);

// Good: Caller obtains the span directly via FontStream()->span().
class FontCacheEntry {
 public:
  RetainPtr<CFX_ReadOnlyFixedSizeDataVectorStream> FontStream() const {
    return font_stream_;
  }
};
auto data = entry->FontStream()->span();
```
