---
name: pdfium/revert-inplace-mutations-on-error-paths
description: When mutating caller-owned objects or buffers in-place prior to fallible operations, revert modifications on error and early-return paths before returning failure status.
rubric: correctness
severity: should_fix
---

**Rule.** When a function applies in-place mutations or format conversions (such
as PreMultiply()) to caller-owned buffers, bitmaps, or in-out parameters before
fallible operations, revert those modifications (e.g., via UnPreMultiply() or an
RAII rollback guard) on all early-return and error bailout paths before
returning a failure status. Never exit with an error code leaving caller data in
a partially modified or corrupted state.

**Why.** Leaving caller-provided objects or buffers modified after a failed
operation corrupts caller state and violates basic error-safety guarantees,
causing visual artifacts, double-conversion bugs, or memory inconsistencies when
the caller reuses or inspects the input after failure.

## Examples

Bad:

```cpp
#if defined(PDF_USE_SKIA)
  if (CFX_GEModule::Get()->UseSkiaRenderer()) {
    pBitmap->PreMultiply();
  }
#endif

  auto device = CFX_RenderDevice::CreateForBitmap(
      pBitmap, !!(flags & FPDF_REVERSE_BYTE_ORDER));
  if (!device) {
    return FPDF_RENDER_FAILED;
  }
```

Good:

```cpp
#if defined(PDF_USE_SKIA)
  if (CFX_GEModule::Get()->UseSkiaRenderer()) {
    pBitmap->PreMultiply();
  }
#endif

  auto device = CFX_RenderDevice::CreateForBitmap(
      pBitmap, !!(flags & FPDF_REVERSE_BYTE_ORDER));
  if (!device) {
#if defined(PDF_USE_SKIA)
    if (CFX_GEModule::Get()->UseSkiaRenderer() &&
        !context->return_premultiplied_) {
      pBitmap->UnPreMultiply();
    }
#endif  // defined(PDF_USE_SKIA)
    return FPDF_RENDER_FAILED;
  }
```
