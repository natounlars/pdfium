---
name: pdfium/fill-buffer-subspans-with-reinterpret-span
description: When populating typed values into a subrange of a byte buffer, use fxcrt::reinterpret_span<T>() on the target subspan instead of copying from intermediate variables
rubric: readability
severity: should_fix
---

**Rule.** When populating or writing typed values into a subrange of a byte
buffer, use `fxcrt::reinterpret_span<T>()` on the destination subspan directly.
Avoid populating an intermediate local variable and then copying its bytes into
the buffer with `fxcrt::Copy()`.

**Why.** Directly reinterpreting the destination byte subspan as a typed span
avoids allocating an intermediate local variable and performing an extra memory
copy, resulting in cleaner and more concise code.

## Examples

Bad:

```cpp
uint32_t random_value;
FX_Random::Fill(pdfium::span_from_ref(random_value));
fxcrt::Copy(pdfium::byte_span_from_ref(random_value),
            pdfium::span(buf).subspan<12, 4>());
```

Good:

```cpp
FX_Random::Fill(
    fxcrt::reinterpret_span<uint32_t>(pdfium::span(buf).subspan<12, 4>()));
```
