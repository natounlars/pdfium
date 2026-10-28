---
name: pdfium/core/stream-font-outlines-via-generic-outline-pen
description: When extracting font outlines or computing glyph bounds, accept or pass generic `&mut impl OutlinePen` (like `BoundsPen`) instead of heap-allocated `Outline` buffers
rubric: safety
severity: should_fix
---

**Rule.** In Skrifa and font outline drawing or extraction functions, accept
`&mut impl OutlinePen` rather than concrete outline buffers (such as `&mut
Outline`). When calculating bounds or extents, pass a streaming accumulator
(such as `BoundsPen` implementing `OutlinePen`) directly to the outline
extractor rather than buffering path verbs and coordinates into intermediate
heap-allocated `Outline` or `Vec` collections.

**Why.** Accepting generic `OutlinePen` implementations enables callers to
stream Bézier curve drawing commands directly into specialized, zero-allocation
consumers (such as `BoundsPen` for bounding-box calculations) without allocating
heap vectors for outline verbs and points. It avoids vector resizing overhead
and unifies glyph drawing and bounding box calculation across TrueType, CFF, and
other font formats in a single zero-allocation pass.

## Examples

Bad:

```cpp
// Callee accepts concrete buffer, forcing caller to allocate:
fn outline_impl(&self, gid: u32, ppem: Option<f32>, outline: &mut Outline) -> Option<()> {
    // ...
}

// Caller buffers full outline into heap vectors to compute bounds:
fn get_glyph_bounds(&self, gid: u32) -> BoundingBox {
    let mut outline = Outline { verbs: Vec::new(), points: Vec::new() };
    if self.outline_impl(gid, None, &mut outline).is_some() {
        let mut x_min = f32::MAX;
        for p in &outline.points {
            x_min = x_min.min(p.x);
        }
        // ...
    }
    // ...
}
```

Good:

```cpp
// Callee accepts generic OutlinePen:
fn outline_impl(
    &self,
    gid: u32,
    ppem: Option<f32>,
    outline: &mut impl OutlinePen,
) -> Option<Option<f32>> {
    // ...
}

// Caller streams directly into BoundsPen with zero heap allocations:
fn get_glyph_bounds(&self, gid: u32) -> BoundingBox {
    let mut pen = BoundsPen::new();
    if self.outline_impl(gid, None, &mut pen).is_some() {
        pen.to_bounding_box()
    } else {
        BoundingBox { x_min: 0.0, y_min: 0.0, x_max: 0.0, y_max: 0.0 }
    }
}
```
