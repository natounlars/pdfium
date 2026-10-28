---
name: pdfium/core/prefix-backend-files-and-classes-with-subsystem-identifier
description: When adding or relocating files and classes to backend or platform directories in core/fxge, prefix filenames and class names with the backend identifier
rubric: readability
severity: should_fix
---

**Rule.** When adding or relocating files and classes into backend or platform
directories in core/fxge/ (such as agg/, skia/, or win32/), prefix both
filenames (e.g. cfx_agg_imagerenderer.h) and class names (e.g.
CFX_AggImageRenderer) with the corresponding backend identifier. Do not leave
backend-specific implementations with generic, un-prefixed names.

**Why.** Consistent naming prefixes prevent name collisions between generic
interfaces and backend-specific implementations, make symbols easily
identifiable in stack traces and search results, and maintain uniformity across
backend directories.

## Examples

Bad:

```cpp
// In core/fxge/agg/cfx_imagerenderer.h:
class CFX_ImageRenderer : public RenderDeviceDriverIface::Continuation {
  // ...
};
```

Good:

```cpp
// In core/fxge/agg/cfx_agg_imagerenderer.h:
class CFX_AggImageRenderer : public RenderDeviceDriverIface::Continuation {
  // ...
};
```
