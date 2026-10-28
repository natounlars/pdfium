---
name: pdfium/core/use-fx2dsizeordie-for-2d-sizes
description: When computing 2D buffer dimensions, capacities, pitches, or byte allocations, use Fx2DSizeOrDie instead of manual multi-step FX_SAFE_SIZE_T or CheckedNumeric multiplication
rubric: readability
severity: nit
---

**Rule.** When computing 2D buffer dimensions, vector allocations, pitch
offsets, or byte capacities (such as width * height, dest_pitch * height, or
count * element_size), use Fx2DSizeOrDie(w, h) from core/fxcrt/fx_2d_size.h
instead of writing multi-step FX_SAFE_SIZE_T or CheckedNumeric multiplication
and .ValueOrDie() boilerplate.

**Why.** Fx2DSizeOrDie() cleanly encapsulates safe checked multiplication and
crash-on-overflow into a single concise expression, eliminating verbose
multi-line arithmetic boilerplate while ensuring arithmetic overflow safety
across buffer and image sizing operations.

## Examples

Bad:

```cpp
// Multi-line FX_SAFE_SIZE_T calculation for 2D buffer resizing:
FX_SAFE_SIZE_T mask_size = mask_width;
mask_size *= mask_height;
mask_buf.resize(mask_size.ValueOrDie());

// Verbose CheckedNumeric multiplication for byte capacity:
FX_SAFE_SIZE_T table_size = palette_size;
table_size *= 3;
DataVector<uint8_t> color_table(table_size.ValueOrDie());
```

Good:

```cpp
// Use Fx2DSizeOrDie for concise 2D sizing:
mask_buf.resize(Fx2DSizeOrDie(mask_width, mask_height));

// Use Fx2DSizeOrDie for element and pitch allocations:
DataVector<uint8_t> color_table(Fx2DSizeOrDie(palette_size, 3));
```
