---
name: pdfium/core/blend-premultiplied-pixels-directly-in-premultiplied-space
description: When blending or compositing premultiplied-alpha pixels, compute blend equations directly in premultiplied space instead of round-tripping through unpremultiplied color conversions
rubric: safety
severity: should_fix
---

**Rule.** When blending or compositing premultiplied-alpha pixel data, evaluate
the blending equations directly in premultiplied color space. Do not convert
premultiplied inputs to unpremultiplied color components only to blend and
convert back.

**Why.** Converting premultiplied pixels to unpremultiplied colors and back
requires expensive per-pixel integer division and multiplication inside
rasterization loops, and introduces quantization error from intermediate
rounding.

## Examples

Bad:

```cpp
FX_BGR_STRUCT<int> input_unpremul = UnPremultiplyBgr(input);
FX_BGR_STRUCT<int> output_unpremul = UnPremultiplyBgr(output);
FX_BGR_STRUCT<int> blended_color{
    .blue = Blend(blend_type, output_unpremul.blue, input_unpremul.blue),
    .green = Blend(blend_type, output_unpremul.green, input_unpremul.green),
    .red = Blend(blend_type, output_unpremul.red, input_unpremul.red)};
CompositePixelBgraPremul2BgraPremulCommonFinish(input, output, blended_color);
```

Good:

```cpp
FX_RGB_STRUCT<uint8_t> blended =
    BlendPremulSeparable(input, output, blend_type);
output.blue = blended.blue;
output.green = blended.green;
output.red = blended.red;
output.alpha = AlphaUnion(output.alpha, input.alpha);
```
