---
name: pdfium/extract-repeated-property-checks-into-helpers
description: When performing repetitive multi-field comparisons or property checks across multiple instances, extract the check into a named helper predicate instead of chaining comparisons inline.
rubric: design
severity: nit
---

**Rule.** Extract repetitive multi-field comparisons or component property
checks (such as verifying whether an RGB color's channels are identical to
determine if it is grayscale) into dedicated, well-named helper functions. Do
not unpack fields into intermediate local variables and chain equality
comparisons inline across multiple instances at call sites.

**Why.** Inlining repetitive field extractions and chained comparisons pollutes
local scopes with boilerplate variables, obscures the high-level intent of the
check, and increases the likelihood of typos or missed field checks across
instances.

## Examples

Bad:

```cpp
uint8_t r0 = FXARGB_R(source->GetPaletteArgb(0));
uint8_t g0 = FXARGB_G(source->GetPaletteArgb(0));
uint8_t b0 = FXARGB_B(source->GetPaletteArgb(0));
uint8_t r1 = FXARGB_R(source->GetPaletteArgb(1));
uint8_t g1 = FXARGB_G(source->GetPaletteArgb(1));
uint8_t b1 = FXARGB_B(source->GetPaletteArgb(1));
use_two_colors = r0 == g0 && g0 == b0 && r1 == g1 && g1 == b1;
```

Good:

```cpp
namespace {

bool IsRGBColorGrayScale(uint32_t color) {
  return FXARGB_R(color) == FXARGB_G(color) &&
         FXARGB_R(color) == FXARGB_B(color);
}

}  // namespace
...
uint32_t palette_color0 = source->GetPaletteArgb(0);
uint32_t palette_color1 = source->GetPaletteArgb(1);
use_two_colors = IsRGBColorGrayScale(palette_color0) &&
                 IsRGBColorGrayScale(palette_color1);
```
