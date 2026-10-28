---
name: pdfium/core/test-path-geometry-clipping-per-element-type
description: When modifying path geometry clipping or coordinate transformations in fxge, verify dedicated test coverage exists for each affected path element type, including lines and bezier curves
rubric: testing
severity: should_fix
---

**Rule.** When altering path processing, coordinate clipping, or point
transformation algorithms in core/fxge/, ensure changes include dedicated test
cases (such as pixel tests) for every path element type touched by the
transformation. Do not apply geometric clipping or scaling assumptions tailored
for linear segments to non-linear primitives like bezier control points without
verifying behavior with tests.

**Why.** Linear path segments and curved elements (such as quadratic or cubic
bezier curves) have fundamentally different geometric constraints; applying
slope-preserving or coordinate-clipping transformations to curve control points
can distort curvature, shift extrema, or produce rendering artifacts unless
verified by pixel or integration tests.

## Examples

Bad:

```cpp
// Applying linear coordinate clipping to bezier control points without test coverage:
pos0 = HardClipScaled(prev_pos, pos0);
pos = HardClipScaled(pos0, pos);
pos2 = HardClipScaled(pos, pos2);
pos3 = HardClipScaled(pos2, pos3);
agg::curve4 curve(pos0.x, pos0.y, pos.x, pos.y, pos2.x, pos2.y, pos3.x, pos3.y);
```

Good:

```cpp
// Retaining existing clipping for curves while adding pixel tests for modified linear paths:
pos0 = HardClip(pos0);
pos2 = HardClip(pos2);
pos3 = HardClip(pos3);
agg::curve4 curve(pos0.x, pos0.y, pos.x, pos.y, pos2.x, pos2.y, pos3.x, pos3.y);
```
