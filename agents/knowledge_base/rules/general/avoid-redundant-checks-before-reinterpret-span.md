---
name: pdfium/avoid-redundant-checks-before-reinterpret-span
description: When converting buffer or byte spans with fxcrt::reinterpret_span, omit redundant caller-side size divisibility and alignment assertions already enforced internally
rubric: readability
severity: nit
---

**Rule.** Do not add redundant size divisibility, byte count, or alignment
checks (such as DCHECK_EQ(size % sizeof(T), 0u) or pointer alignment assertions)
before calling fxcrt::reinterpret_span<T>(). Call fxcrt::reinterpret_span<T>()
directly, as it internally enforces element-size divisibility and alignment
preconditions via CHECK assertions.

**Why.** fxcrt::reinterpret_span<T>() already validates that the source span's
byte size is an exact multiple of sizeof(T) and that the underlying data pointer
satisfies alignof(T). Adding caller-side DCHECK or CHECK assertions duplicates
these invariant checks and clutters call sites.

## Examples

Bad:

```cpp
DCHECK_EQ(pitch % sizeof(uint32_t), 0u);
auto span32 = fxcrt::reinterpret_span<const uint32_t>(byte_span);
```

Good:

```cpp
auto span32 = fxcrt::reinterpret_span<const uint32_t>(byte_span);
```
