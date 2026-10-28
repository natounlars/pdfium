---
name: pdfium/core/use-calculate-pitch-helpers
description: When computing or validating bitmap/image row pitch and stride against dimensions, use fxge::CalculatePitch32 or fxge::CalculatePitch8 instead of manual bit-shift or inverted arithmetic
rubric: readability
severity: should_fix
---

**Rule.** When calculating or validating image/bitmap row pitch or stride (bytes
per row aligned to 8-bit or 32-bit boundaries), use `fxge::CalculatePitch8()` or
`fxge::CalculatePitch32()` (or their `*OrDie` variants) and compare against
`pitch`. Do not write manual bit-shift formulas (e.g., `((width * bpp + 31) >>
5) << 2`) or manual inverted arithmetic (e.g., dividing pitch by bits-per-pixel
to compute a maximum safe width).

**Why.** Manual pitch calculations duplicate alignment and quantization logic
and risk integer overflow or truncation on untrusted image dimensions. Inverted
division arithmetic is error-prone, risks miscalculating boundary conditions,
and obscures stride validation. The `fxge::CalculatePitch` helpers encapsulate
safe arithmetic via `FX_SAFE_UINT32`, handle alignment rounding, and safely
return `std::nullopt` on overflow.

## Examples

Bad:

```cpp
// Variant 1: Open-coded bit-shift pitch calculation.
if (pitch < ((image->comps[0].w * 8 * channel_count + 31) >> 5) << 2) {
  return false;
}

// Variant 2: Manual inverted division to check width bounds.
FX_SAFE_UINT32 maximum_safe_width = pitch;
maximum_safe_width *= 8;
maximum_safe_width /= bpp;
if (static_cast<int32_t>(width) > maximum_safe_width.ValueOrDefault(0)) {
  return std::nullopt;
}
```

Good:

```cpp
// Variant 1: Forward calculation with standard 32-bit aligned helper.
std::optional<uint32_t> calculated_pitch =
    fxge::CalculatePitch32(8 * channel_count, image->comps[0].w);
if (!calculated_pitch.has_value() || pitch < calculated_pitch.value()) {
  return false;
}

// Variant 2: Forward validation with standard 8-bit aligned helper.
std::optional<uint32_t> actual_pitch =
    fxge::CalculatePitch8(bpp, /*components=*/1, width);
if (!actual_pitch.has_value() || pitch < actual_pitch.value()) {
  return std::nullopt;
}
```
