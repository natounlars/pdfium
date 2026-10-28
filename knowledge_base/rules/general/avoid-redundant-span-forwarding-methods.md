---
name: pdfium/avoid-redundant-span-forwarding-methods
description: When defining container or buffer wrapper classes that expose a span() accessor, do not add redundant forwarding helpers like subspan(), first(), or last()
rubric: design
severity: should_fix
---

**Rule.** Do not add redundant forwarding methods (such as subspan(), first(),
last(), or split_at()) on container or buffer wrapper classes that already
expose a span() accessor. Let callers perform slicing and subspan operations
directly on the returned span.

**Why.** Exposing a span() accessor already grants callers access to the full
pdfium::span interface. Mirroring span slicing methods directly on the wrapper
class bloats the class interface with redundant boilerplate and maintenance
overhead.

## Examples

Bad:

```cpp
class MappedDataBytes {
 public:
  pdfium::span<const uint8_t> span() const { return mapping_; }
  pdfium::span<const uint8_t> subspan(size_t offset) const {
    return span().subspan(offset);
  }
  pdfium::span<const uint8_t> first(size_t count) const {
    return span().first(count);
  }
};
```

Good:

```cpp
class MappedDataBytes {
 public:
  pdfium::span<const uint8_t> span() const { return mapping_; }
};
```
