---
name: pdfium/core/use-bitmap-composition-not-transfer-for-overlapping-graphics
description: When compositing overlapping graphics onto bitmaps, add dedicated Composite* member methods on CFX_DIBitmap rather than altering TransferBitmap or defining local helpers
rubric: design
severity: should_fix
---

**Rule.** When accumulating overlapping glyphs or mask graphics onto bitmaps,
use dedicated compositing methods rather than altering general transfer routines
(like TransferBitmap) with conditional branches. Implement bitmap buffer
compositing and raster operations as member methods on CFX_DIBitmap (following
the Composite*Bitmap or Composite*Mask naming pattern) rather than as file-local
static helper functions in CFX_RenderDevice or other renderer files.

**Why.** TransferBitmap routines have a strict contract to overwrite destination
pixels completely, so modifying them to preserve background pixels breaks
non-compositing callers. Implementing compositing routines directly on
CFX_DIBitmap encapsulates pixel buffer manipulation and enables reuse across
rendering pipelines.

## Examples

Bad:

```cpp
// Anti-pattern 1: Modifying TransferBitmap to preserve destination pixels
if (src_scan[src_idx / 8] & (1 << (7 - src_idx % 8))) {
  dest_scan[dest_idx / 8] |= 1 << (7 - dest_idx % 8);
} else if (dest_scan[dest_idx / 8] == 0) {
  dest_scan[dest_idx / 8] &= ~(1 << (7 - dest_idx % 8));
}

// Anti-pattern 2: File-local compositing helper in cfx_renderdevice.cpp
namespace {
void Composite1bppBitmap(const RetainPtr<CFX_DIBBase>& target,
                         int dest_left, int dest_top, int width, int height,
                         const RetainPtr<CFX_DIBBase>& src,
                         int src_left, int src_top);
}
```

Good:

```cpp
// Transfer methods maintain strict overwrite contract:
if (src_scan[src_idx / 8] & (1 << (7 - src_idx % 8))) {
  dest_scan[dest_idx / 8] |= 1 << (7 - dest_idx % 8);
} else {
  dest_scan[dest_idx / 8] &= ~(1 << (7 - dest_idx % 8));
}

// Compositing implemented as CFX_DIBitmap member method:
void CFX_DIBitmap::CompositeOneBPPMask(int dest_left, int dest_top,
                                      int width, int height,
                                      const RetainPtr<CFX_DIBBase>& src,
                                      int src_left, int src_top);

// Call site in CFX_RenderDevice:
bitmap->CompositeOneBPPMask(point.value().x, point.value().y,
                            glyph->GetWidth(), glyph->GetHeight(), glyph, 0, 0);
```
