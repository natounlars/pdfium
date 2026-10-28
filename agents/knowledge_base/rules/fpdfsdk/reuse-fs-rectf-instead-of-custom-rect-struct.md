---
name: pdfium/fpdfsdk/reuse-fs-rectf-instead-of-custom-rect-struct
description: When defining bounding box or coordinate structures in SDK code or embedder tests, reuse existing FS_RECTF instead of declaring custom rect structs
rubric: design
severity: should_fix
---

**Rule.** When representing floating-point rectangular bounding boxes or
coordinate extents in fpdfsdk or embedder tests, reuse the public FS_RECTF
structure from public/fpdfview.h. Do not declare ad-hoc or redundant local
structs (such as custom Rect or RectEdges types) for rectangle bounds.

**Why.** PDFium's public C API already provides standard coordinate structures
such as FS_RECTF. Defining redundant local structs introduces unnecessary type
declarations, conversion boilerplate, and maintenance overhead across embedder
tests.

## Examples

Bad:

```cpp
struct RectEdges {
  float left;
  float right;
  float bottom;
  float top;
};

void CheckBounds(const RectEdges& edges);
```

Good:

```cpp
// Reuse standard FS_RECTF from public/fpdfview.h.
void CheckBounds(const FS_RECTF& rect);
```
