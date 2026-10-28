---
name: pdfium/provide-convenience-overloads-for-boilerplate-parameters
description: When defining functions where most callers pass identical boilerplate sentinel arguments like nullptr or false, provide convenience overloads omitting trailing parameters
rubric: readability
severity: should_fix
---

**Rule.** When designing or modifying functions where most callers pass
identical boilerplate sentinel arguments (such as `nullptr`, `false`, or default
configurations for trailing parameters), provide a simpler convenience overload
that omits those trailing parameters and forwards to the full implementation.
Keep call sites clean and reserve the multi-parameter overload for callers that
genuinely require specialized options.

**Why.** Forcing all callers to supply unused sentinel or default arguments
clutters call sites with repetitive boilerplate and obscures which callers
actually depend on specialized options. Convenience overloads reduce cognitive
load and simplify call sites.

## Examples

Bad:

```cpp
// All callers forced to pass unused/null trailing parameters:
bitmap->CompositeBitmap(dest_left, dest_top, width, height, source,
                        src_left, src_top, blend_type,
                        /*clip_rect=*/nullptr, /*clip_mask=*/nullptr,
                        /*bRgbByteOrder=*/false);
```

Good:

```cpp
// Overload provided for the common case, forwarding default arguments:
bool CompositeBitmap(int dest_left, int dest_top, int width, int height,
                     RetainPtr<const CFX_DIBBase> source, int src_left,
                     int src_top, BlendMode blend_type);

bitmap->CompositeBitmap(dest_left, dest_top, width, height, source,
                        src_left, src_top, blend_type);
```
