---
name: pdfium/use-sizeof-for-stride-and-element-counts
description: When converting between byte strides, buffer byte lengths, and typed element counts, use sizeof(T) rather than hardcoded numeric literals like 4 or 8
rubric: readability
severity: nit
---

**Rule.** Use sizeof(T) (such as sizeof(uint32_t) or sizeof(uint16_t)) rather
than hardcoded integer literals (such as 4 or 8) when calculating element counts
from byte strides, row pitches, or buffer byte sizes. Avoid raw magic numbers
when scaling or converting between byte offsets and typed element indices.

**Why.** Hardcoded type-size literals like 4 or 8 are magic numbers that obscure
the underlying data type being indexed or divided. Using sizeof(T) explicitly
documents the element type, ensures calculations remain correct if underlying
element types change, and prevents subtle scaling bugs during refactoring.

## Examples

Bad:

```cpp
// Bad: Hardcoded integer literals for element size in stride and buffer math.
const uint32_t line_size = pdfium::checked_cast<uint32_t>(
    stride_ / 4 - BitIndexToAlignedUint32(xs0));
const size_t element_count = byte_buffer.size() / 4;
```

Good:

```cpp
// Good: Explicit sizeof(T) conveys element type and guards against refactoring bugs.
const uint32_t line_size = pdfium::checked_cast<uint32_t>(
    stride_ / sizeof(uint32_t) - BitIndexToAlignedUint32(xs0));
const size_t element_count = byte_buffer.size() / sizeof(uint32_t);
```
