---
name: pdfium/consistent-buffer-access-across-sibling-branches
description: When accessing buffers across symmetrical code paths or switch cases, use consistent buffer types and access patterns rather than mixing spans and raw pointers
rubric: readability
severity: should_fix
---

**Rule.** Maintain consistent buffer access patterns across symmetrical code
paths, switch cases, and sibling branches within a function. Do not mix
span-based indexing in one branch with raw pointer (.data()) access in another
when processing equivalent buffer structures.

**Why.** Inconsistent buffer access across symmetrical branches obscures
developer intent, makes it ambiguous whether bounds-checking differences are
intentional, and increases maintenance cognitive load.

## Examples

Bad:

```cpp
switch (shading_type) {
  case ShadingType::kAxial: {
    uint32_t* dib_buf =
        fxcrt::reinterpret_span<uint32_t>(bmp->GetWritableScanline(row)).data();
    dib_buf[col] = argb;
    break;
  }
  case ShadingType::kRadial: {
    auto dib_buf =
        fxcrt::reinterpret_span<uint32_t>(bmp->GetWritableScanline(row));
    dib_buf[col] = argb;
    break;
  }
}
```

Good:

```cpp
switch (shading_type) {
  case ShadingType::kAxial: {
    auto dib_buf = bmp->GetWritableScanlineAs<uint32_t>(row);
    dib_buf[col] = argb;
    break;
  }
  case ShadingType::kRadial: {
    auto dib_buf = bmp->GetWritableScanlineAs<uint32_t>(row);
    dib_buf[col] = argb;
    break;
  }
}
```
