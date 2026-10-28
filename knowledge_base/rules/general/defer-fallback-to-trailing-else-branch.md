---
name: pdfium/defer-fallback-to-trailing-else-branch
description: Compute fallback values and runtime feature checks lazily in trailing else branches or behind early returns instead of evaluating eagerly beforehand
rubric: safety
severity: should_fix
---

**Rule.** When determining variable values across conditional branch chains or
replacing compile-time macros and constexpr constants with runtime feature
checks (such as CFX_DefaultRenderDevice::SkiaPathsIsDefaultRenderer()), do not
eagerly compute fallback values or feature queries before branch conditions are
evaluated. Instead, defer fallback computation to the trailing else branch or
evaluate runtime checks lazily behind preceding exit conditions (such as in a
helper function with early returns).

**Why.** Eagerly computing fallback values or runtime queries before branching
incurs unnecessary execution overhead and dead assignments when preceding
conditions or early returns take precedence. While compile-time constants have
zero runtime cost when bypassed, runtime function calls and fallback
calculations execute unnecessarily unless deferred until their branch is
reached.

## Examples

Bad:

```cpp
// Bad: Fallback expression evaluated eagerly before if/else chain.
bool wide = (view.Front() == 's');
if (modifier == Modifier::kForceUnicode) {
  wide = true;
} else if (modifier == Modifier::kForceAnsi) {
  wide = false;
}

// Bad: Runtime feature check evaluated eagerly before early-exit branch.
const FXDIB_Format kFormat =
    CFX_DefaultRenderDevice::SkiaPathsIsDefaultRenderer()
        ? FXDIB_Format::kRgb32
        : CFX_DIBBase::kPlatformRGBFormat;
if (render_caps & FXRC_ALPHA_OUTPUT) {
  return FXDIB_Format::kArgb;
}
return kFormat;
```

Good:

```cpp
// Good: Fallback evaluation deferred to trailing else branch.
bool wide;
if (modifier == Modifier::kForceUnicode) {
  wide = true;
} else if (modifier == Modifier::kForceAnsi) {
  wide = false;
} else {
  wide = (view.Front() == 's');
}

// Good: Runtime feature check evaluated lazily behind preceding exit condition.
if (render_caps & FXRC_ALPHA_OUTPUT) {
  return FXDIB_Format::kArgb;
}
if (CFX_DefaultRenderDevice::SkiaPathsIsDefaultRenderer()) {
  return FXDIB_Format::kRgb32;
}
return CFX_DIBBase::kPlatformRGBFormat;
```
