---
name: pdfium/avoid-duplicate-fallback-across-preprocessor-conditionals
description: 'When implementing platform- or configuration-specific paths with a default fallback, return early inside guarded #if blocks rather than duplicating fallbacks in #else'
rubric: readability
severity: should_fix
---

**Rule.** When implementing platform- or configuration-dependent logic (such as
feature implementations, renderer dispatch, or test expectation lambdas) that
falls back to a default value or call, return early inside guarded `#if` blocks
when specialized behavior is active. Place a single unconditional fallback at
the end of the function or lambda rather than duplicating the fallback inside
both the `#if` branch and an `#else` block.

**Why.** Duplicating fallback returns or function calls across `#if` and `#else`
blocks introduces redundant boilerplate, obscures the core control flow, and
increases maintenance overhead if default arguments, signatures, or values
change. Returning specialized cases early flattens control flow and keeps
platform- or configuration-specific overrides isolated while maintaining a
unified fallback path.

## Examples

Bad:

```cpp
// Feature implementation:
#if defined(PDF_ENABLE_SKIA)
  return SkiaIsDefaultRenderer()
             ? AttachSkiaImpl(std::move(pBitmap), bRgbByteOrder,
                              std::move(pBackdropBitmap), bGroupKnockout)
             : AttachAggImpl(std::move(pBitmap), bRgbByteOrder,
                             std::move(pBackdropBitmap), bGroupKnockout);
#else
  return AttachAggImpl(std::move(pBitmap), bRgbByteOrder,
                       std::move(pBackdropBitmap), bGroupKnockout);
#endif

// Test expectation lambda:
const char* checksum = []() {
#if BUILDFLAG(IS_APPLE)
  if (CFX_DefaultRenderDevice::SkiaIsDefaultRenderer()) {
    return "0832157462ea70fbbf053e14b1d6457f";
  }
  return "41debc60cf2a8f74c710ec6082d77b18";
#else
  return "0832157462ea70fbbf053e14b1d6457f";
#endif
}();
```

Good:

```cpp
// Feature implementation:
#if defined(PDF_ENABLE_SKIA)
  if (SkiaIsDefaultRenderer()) {
    return AttachSkiaImpl(std::move(pBitmap), bRgbByteOrder,
                          std::move(pBackdropBitmap), bGroupKnockout);
  }
#endif
  return AttachAggImpl(std::move(pBitmap), bRgbByteOrder,
                       std::move(pBackdropBitmap), bGroupKnockout);

// Test expectation lambda:
const char* checksum = []() {
#if BUILDFLAG(IS_APPLE)
  if (!CFX_DefaultRenderDevice::SkiaIsDefaultRenderer()) {
    return "41debc60cf2a8f74c710ec6082d77b18";
  }
#endif
  return "0832157462ea70fbbf053e14b1d6457f";
}();
```
