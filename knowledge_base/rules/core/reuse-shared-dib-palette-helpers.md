---
name: pdfium/core/reuse-shared-dib-palette-helpers
description: When generating, interpolating, or extracting bitmap palettes in renderer device code, reuse shared DIB helpers like CFX_ImageStretcher rather than open-coding interpolation loops
rubric: design
severity: should_fix
---

**Rule.** When generating, interpolating, or extracting bitmap palettes (such as
upsampling or stretching 1bpp source bitmaps to 256-color palettes) in renderer
device code, reuse existing shared DIB helpers like
`CFX_ImageStretcher::BuildPaletteFrom1BppSource()` and
`CFX_DIBBase::BuildPalette()`. Do not open-code manual linear RGB/ARGB color
interpolation loops or duplicate palette construction across renderer backends.

**Why.** Duplicating palette generation and color interpolation across
individual device and rendering backends (such as Skia, AGG, or platform
drivers) increases maintenance burden and risks subtle color calculation
discrepancies or behavioral inconsistencies across renderers.

## Examples

Bad:

```cpp
// In renderer-specific device code (e.g. fx_skia_device.cpp):
for (int i = 0; i < 256; ++i) {
  int a = a0 + (a1 - a0) * i / 255;
  int r = r0 + (r1 - r0) * i / 255;
  int g = g0 + (g1 - g0) * i / 255;
  int b = b0 + (b1 - b0) * i / 255;
  new_palette[i] = ArgbEncode(a, r, g, b);
}
```

Good:

```cpp
// In renderer-specific device code (e.g. fx_skia_device.cpp):
CFX_ImageStretcher::BuildPaletteFrom1BppSource(pSource, new_palette);
// Or when building directly from source bitmap:
DataVector<uint32_t> palette = BuildPaletteFrom1BppSource(source);
```
