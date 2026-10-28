---
name: pdfium/configure-options-struct-over-redundant-parameters
description: When modifying or calling functions that accept an options or configuration struct, configure existing struct fields instead of adding redundant function parameters
rubric: design
severity: should_fix
---

**Rule.** When a function already accepts an options or configuration struct
(such as `FXDIB_ResampleOptions` or `CFX_RenderOptions`), configure or extend
existing fields on that struct instead of adding redundant function parameters
or extra boolean flags.

**Why.** Adding separate parameters alongside an existing options struct bloats
function signatures, creates redundant control paths, and prevents callers from
reusing configuration state across related calls.

## Examples

Bad:

```cpp
// Redundant boolean parameter added when FXDIB_ResampleOptions is already passed:
bool CFX_SkiaDeviceDriver::StartDIBitsSkia(
    RetainPtr<const CFX_DIBBase> pSource,
    int bitmap_alpha,
    uint32_t argb,
    const CFX_Matrix& matrix,
    const FXDIB_ResampleOptions& options,
    BlendMode blend_type,
    bool optimize_sampling_option);
```

Good:

```cpp
// Configure fields on the existing options struct instead of adding extra parameters:
FXDIB_ResampleOptions sampling_options = options;
sampling_options.bNoSmoothing = true;
return StartDIBitsSkia(pSource, bitmap_alpha, argb, matrix,
                       sampling_options, blend_type);
```
