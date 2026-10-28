---
name: pdfium/core/prefer-skautocanvasrestore-over-manual-restore
description: When managing canvas state or layers in Skia rendering code, prefer RAII SkAutoCanvasRestore over manual canvas_->restore() calls
rubric: readability
severity: should_fix
---

**Rule.** In Skia device rendering code, use RAII canvas restorers like
SkAutoCanvasRestore rather than manual canvas_->restore() calls to manage canvas
transformations, save levels, and layer lifecycles. Rely on scoped RAII
restoration across early returns or function exits instead of maintaining manual
state-tracking boolean flags.

**Why.** Manual restore() calls require explicit tracking across branching paths
and early returns, increasing the risk of mismatched save/restore pairs and
canvas state leaks. Scoped RAII restorers automatically and reliably reset
canvas state upon exiting scope, simplifying control flow.

## Examples

Bad:

```cpp
canvas_->saveLayer(nullptr, &path_paint);
DrawPathImpl(stroke_outline, layer_paint);
stroke_already_done = true;

canvas_->restore();
```

Good:

```cpp
SkAutoCanvasRestore scoped_save_restore(canvas_, /*doSave=*/true);
canvas_->saveLayer(nullptr, &path_paint);
DrawPathImpl(stroke_outline, layer_paint);

return true;  // RAII guard automatically restores layers on scope exit
```
