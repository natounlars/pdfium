---
name: pdfium/use-cfx-point-for-coordinates
description: When passing or receiving 2D coordinates or dimensions, bundle x/y or width/height into CFX_Point/CFX_PointF or CFX_Size/CFX_SizeF instead of separate scalar parameters
rubric: readability
severity: should_fix
---

**Rule.** When defining or calling internal functions, methods, or test helpers
that accept 2D coordinates (x, y) or 2D dimensions/extents/resolutions (width,
height, DPI), bundle the values into structured geometry types—`CFX_Point` /
`CFX_PointF` (or `CFX_Point16`) for coordinates and `CFX_Size` / `CFX_SizeF` for
dimensions—rather than passing separate scalar parameters. Pass structured point
and size parameters by value or by const reference (e.g., `const CFX_PointF&`,
`const CFX_Size&`).

**Why.** Bundling coordinate pairs and dimensions into structured geometry types
(`CFX_Point`/`CFX_PointF` and `CFX_Size`/`CFX_SizeF`) reduces parameter count,
clarifies API intent, groups cohesive values, and eliminates argument-order
transposition bugs (such as accidentally swapping x and y, or width and height)
at call sites.

## Examples

Bad:

```cpp
// Bad: Passing separate scalar parameters for 2D coordinates
void InsertNewTextObject(const FPDF_PAGE& page,
                         FPDF_FONT font,
                         FPDF_WIDESTRING text,
                         float x,
                         float y) {
  // ...
}

// Bad: Passing separate scalar parameters for 2D dimensions
bool StartLoadDIBBase(const RetainPtr<CPDF_Stream>& stream,
                      bool is_inline,
                      const CPDF_Dictionary* page_resources,
                      uint32_t device_width,
                      uint32_t device_height);
```

Good:

```cpp
// Good: Bundling 2D coordinates into a strongly typed CFX_PointF
void InsertNewTextObject(const FPDF_PAGE& page,
                         FPDF_FONT font,
                         FPDF_WIDESTRING text,
                         const CFX_PointF& point) {
  // ...
}

// Good: Bundling 2D dimensions into a structured CFX_Size
bool StartLoadDIBBase(const RetainPtr<CPDF_Stream>& stream,
                      bool is_inline,
                      const CPDF_Dictionary* page_resources,
                      const CFX_Size& max_size_required);
```
