---
name: pdfium/guard-multiplicative-calculations-against-integer-overflow
description: When computing buffer sizes, vector capacities, offsets, or scaling, guard multiplicative arithmetic against integer overflow using Fx2DSizeOrDie, CheckMul, or checked numerics
rubric: correctness
severity: should_fix
---

**Rule.** Guard multiplicative arithmetic—including buffer sizing, vector
allocations, bit/byte offset calculations, 2D dimension multiplication (such as
width * height or cols * rows), and multi-step scaling—against integer overflow.
Never use raw unchecked integer multiplication for dynamic allocations or
offsets. When computing 2D allocations or reservations, use Fx2DSizeOrDie(w, h)
or pdfium::CheckMul(). For dynamic component counts or multi-step scaling, use
checked arithmetic types (FX_SAFE_SIZE_T, FX_SAFE_INT32, FX_SAFE_UINT32,
pdfium::CheckedNumeric<T>) and perform intermediate arithmetic directly on the
wrappers rather than extracting raw scalar values via .ValueOrDie().

**Why.** Unchecked multiplication of untrusted dimensions, component counts, or
dynamic sizes can silently overflow and wrap around, causing undersized buffer
allocations, out-of-bounds memory accesses, and severe security vulnerabilities.
Extracting raw integer values via .ValueOrDie() before completing intermediate
calculations bypasses overflow detection, whereas safe arithmetic wrappers and
helpers like Fx2DSizeOrDie and pdfium::CheckMul enforce overflow safety.

## Examples

Bad:

```cpp
// 1. Raw unchecked multiplication when sizing 2D buffer or vector:
jpx_inline_data_.data.reserve(width * height);
bits_.resize(numcols * numrows, 2);

// 2. Unchecked bit/byte offset calculation from image properties:
uint64_t bit_pos = col * bpc * components;

// 3. Unwrapping safe numeric wrapper before completing arithmetic:
if (nPixelCount.IsValid() &&
    nPixelCount.ValueOrDie() <
        static_cast<int>(nMaxColors.ValueOrDie()) * 3 / 2) {
  // ...
}
```

Good:

```cpp
// 1. Use Fx2DSizeOrDie for 2D dimension sizing:
jpx_inline_data_.data.reserve(Fx2DSizeOrDie(width, height));
bits_.resize(Fx2DSizeOrDie(numcols, numrows), 2);

// 2. Use checked arithmetic for bit/byte offsets:
uint64_t bit_pos = pdfium::CheckMul(col, bpc, comp_data.size()).ValueOrDie();

// 3. Perform scaling calculations directly on safe numeric wrapper:
FX_SAFE_INT32 safe_max = nMaxColors;
safe_max *= 3;
safe_max /= 2;
if (nPixelCount.IsValid() && safe_max.IsValid() &&
    nPixelCount.ValueOrDie() < safe_max.ValueOrDie()) {
  // ...
}
```
