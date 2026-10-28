---
name: pdfium/use-unsigned-types-for-pixel-components-and-bit-values
description: When storing or comparing pixel components, bit extraction values, or color key bounds, use unsigned types like uint32_t instead of signed int
rubric: readability
severity: nit
---

**Rule.** When defining data structures or variables for pixel components, color
key bounds, bit fields, or values returned from bit/byte extraction helpers
(such as GetBits8() or CFX_BitStream::GetBits()), use unsigned integer types
(such as uint32_t or uint8_t) rather than signed int. Avoid casting unsigned bit
extraction results with static_cast<int> or comparing signed bounds against
unsigned sample values.

**Why.** Bit extraction helpers, channel masks, and byte buffers represent raw
bit patterns that naturally evaluate to unsigned integers. Using signed types
like int forces redundant static_cast<int> conversions, risks signed/unsigned
comparison mismatches, and obscures the bit-level representation of image data.

## Examples

Bad:

```cpp
struct DIB_COMP_DATA {
  int color_key_min_;
  int color_key_max_;
};

int val = static_cast<int>(GetBits8(src_span, bit_pos, bpc));
if (val < comp_data[i].color_key_min_ ||
    val > comp_data[i].color_key_max_) {
  return false;
}
```

Good:

```cpp
struct DIB_COMP_DATA {
  uint32_t color_key_min_;
  uint32_t color_key_max_;
};

uint32_t val = GetBits8(src_span, bit_pos, bpc);
if (val < comp_data[i].color_key_min_ ||
    val > comp_data[i].color_key_max_) {
  return false;
}
```
