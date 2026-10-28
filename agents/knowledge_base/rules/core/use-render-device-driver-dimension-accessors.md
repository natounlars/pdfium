---
name: pdfium/core/use-render-device-driver-dimension-accessors
description: When querying dimensions or capabilities within RenderDeviceDriverIface implementations, call driver accessors like GetPixelWidth() rather than inspecting internal canvas or surface objects
rubric: readability
severity: should_fix
---

**Rule.** In RenderDeviceDriverIface (and CFX_RenderDeviceDriver)
implementations, query device dimensions and capabilities using standard driver
accessors like GetPixelWidth() and GetPixelHeight() (or GetDeviceCaps()) rather
than directly reading underlying backend canvas, surface, or bitmap properties.

**Why.** Calling standard driver dimension accessors centralizes dimension
lookups, maintains consistency across rendering drivers (such as Skia, AGG, and
GDI), and avoids coupling driver logic directly to internal backend canvas or
surface structures.

## Examples

Bad:

```cpp
// Direct inspection of backend canvas properties inside a driver method.
rectf.Intersect(CFX_FloatRect(
    0, 0, static_cast<float>(canvas_->imageInfo().width()),
    static_cast<float>(canvas_->imageInfo().height())));
```

Good:

```cpp
// Query device dimensions through standard driver accessor methods.
rectf.Intersect(CFX_FloatRect(
    0, 0, static_cast<float>(GetPixelWidth()),
    static_cast<float>(GetPixelHeight())));
```
