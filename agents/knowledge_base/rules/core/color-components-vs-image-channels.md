---
name: pdfium/core/color-components-vs-image-channels
description: When naming color space and image stream variables or parameters, use 'components' for color dimensions and 'channels' for image buffer samples
rubric: readability
severity: should_fix
---

**Rule.** Follow PDF specification (ISO 32000) terminology when naming color
space and image stream concepts: use 'component' (or 'components') for color
space dimensions and 'channel' (or 'channels') for image stream/buffer samples.
Clearly document when component counts differ from image channel counts (such as
image streams carrying alpha or auxiliary channels).

**Why.** In PDF specifications and image codecs, color spaces define color
components (e.g., 3 for RGB, 4 for CMYK), whereas image streams and pixel
buffers contain channels that may include extra non-color data (such as alpha or
masks). Conflating these terms causes confusion and logic bugs when decoding
images where channel count exceeds color space component count.

## Examples

Bad:

```cpp
// Bad: Conflating color components with image channels in parameter naming.
bool Decode(pdfium::span<uint8_t> dest_buf,
            uint32_t pitch,
            bool swap_rgb,
            uint32_t color_channel_count);
```

Good:

```cpp
// Good: Use component_count for color space dimensions and document differences from image channels.
// `swap_rgb` can only be set when an image's color space type contains at
// least 3 color components. Note that this `component_count` is not
// equivalent to `JpxImageInfo::channels`.
bool Decode(pdfium::span<uint8_t> dest_buf,
            uint32_t pitch,
            bool swap_rgb,
            uint32_t component_count);
```
