---
name: pdfium/prefer-fixed-width-integers-for-format-quantities
description: When declaring parameters, fields, or return values for format-defined quantities or indices, use fixed-width integer types like uint32_t rather than machine-dependent size_t or long
rubric: readability
severity: should_fix
---

**Rule.** When declaring function parameters, struct/class fields, return
values, or variables that represent quantities, indices, counts, or offsets
governed by external file formats, protocols, or specifications (such as
TrueType/OpenType Collection font face indices, glyph indices, table tags, or
PDF object numbers), use exact-width integer types (such as `uint32_t` or
`uint16_t`) instead of machine-dependent types (such as `size_t` or `long`).
Reserve `size_t` for in-memory container sizes, buffer lengths, and byte
offsets.

**Why.** Machine-dependent types such as `size_t` and `long` vary in width
across 32-bit and 64-bit platforms. Using fixed-width integer types (such as
`uint32_t`) accurately reflects format-specified data structures and limits,
prevents platform-dependent behavior or overflow discrepancies across
architectures, and eliminates compiler narrowing warnings (`-Wshorten-64-to-32`)
when interfacing with format-parsing libraries.

## Examples

Bad:

```cpp
// Bad: Using machine-dependent size_t or long for format-defined 32-bit face index.
static RetainPtr<CFX_Face> Open(FT_Library library,
                                const FT_Open_Args* args,
                                size_t face_index);

static RetainPtr<CFX_Face> New(FT_Library library,
                               RetainPtr<Retainable> desc,
                               pdfium::span<const uint8_t> data,
                               unsigned long face_index);
```

Good:

```cpp
// Good: Explicit uint32_t matches format specification portably across 32/64-bit builds.
static RetainPtr<CFX_Face> Open(FT_Library library,
                                const FT_Open_Args* args,
                                uint32_t face_index);

static RetainPtr<CFX_Face> New(FT_Library library,
                               RetainPtr<Retainable> desc,
                               pdfium::span<const uint8_t> data,
                               uint32_t face_index);
```
