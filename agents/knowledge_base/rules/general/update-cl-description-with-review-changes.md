---
name: pdfium/update-cl-description-with-review-changes
description: When writing or updating CL descriptions, summarize secondary refactorings alongside the primary change and update the description when review iterations alter the commit
rubric: readability
severity: should_fix
---

**Rule.** In CL descriptions, summarize any secondary refactorings or cleanups
included alongside the primary change, and update the description when follow-up
review iterations add or modify implementation details, assertions, or
optimizations. Do not leave the commit message describing only a partial or
initial version of the change.

**Why.** The commit message becomes part of the permanent Git repository
history. An incomplete or outdated CL description that omits incidental
refactorings or changes made during review obscures intent and misleads future
maintainers diagnosing regressions or reviewing historical context.

## Examples

Bad:

```cpp
Change SetBitsWithMask() methods to take alpha as a float

Consistently use float values in more of the graphics stack.
SetBitsWithMask() is Skia-only and Skia actually prefers alpha values as
floats.

---

Extract palette creation into helper function

Move the palette creation logic from CFX_ImageStretcher into
CFX_ImageStretcher::BuildPaletteFrom1BppSource() and move
kPaletteSize into cfx_dibbase.h.
```

Good:

```cpp
Change SetBitsWithMask() methods to take alpha as a float

Consistently use float values in more of the graphics stack.
SetBitsWithMask() is Skia-only and Skia actually prefers alpha values as
floats.

Along the way, refactor fx_skia_device.cpp, so SetBitmapPaintForMerge()
has one fewer parameter, considering the only caller passes in a
constant value.

---

Extract palette creation into helper function

Move the palette creation logic from CFX_ImageStretcher into
CFX_ImageStretcher::BuildPaletteFrom1BppSource() and move
kPaletteSize into cfx_dibbase.h so they can be reused by Skia.

Also add DCHECKs verifying alpha values in the helper function,
allowing the stretch loop to elide redundant alpha calculations.
```
