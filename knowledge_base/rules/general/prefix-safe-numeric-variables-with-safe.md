---
name: pdfium/prefix-safe-numeric-variables-with-safe
description: When declaring variables of overflow-checked wrapper types like FX_SAFE_* or pdfium::CheckedNumeric, prefix variable names with safe_ to distinguish them from raw primitives
rubric: readability
severity: nit
---

**Rule.** When declaring variables of checked arithmetic types (such as
FX_SAFE_INT32, FX_SAFE_UINT32, FX_SAFE_SIZE_T, FX_SAFE_FILESIZE, or
pdfium::CheckedNumeric<T>), prefix the identifier with safe_ (e.g. safe_stem_v,
safe_size, safe_offset). Do not name checked arithmetic wrapper objects with
bare scalar names.

**Why.** Prefixing checked arithmetic wrapper objects with safe_ adheres to
PDFium naming conventions and clarifies to readers that the variable is an
overflow-checked wrapper type rather than a raw numeric primitive.

## Examples

Bad:

```cpp
FX_SAFE_INT32 stem_v(m_StemV);
stem_v *= 5;
if (!stem_v.IsValid()) {
  return false;
}
```

Good:

```cpp
FX_SAFE_INT32 safe_stem_v(m_StemV);
safe_stem_v *= 5;
if (!safe_stem_v.IsValid()) {
  return false;
}
```
