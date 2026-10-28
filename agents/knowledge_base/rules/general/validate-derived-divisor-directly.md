---
name: pdfium/validate-derived-divisor-directly
description: When guarding against division by zero for derived divisor expressions, compute the divisor directly and check it for zero instead of testing base operands against sentinel limits
rubric: readability
severity: should_fix
---

**Rule.** When guarding against divide-by-zero or arithmetic overflow in an
expression used as a divisor (such as `row_size + 1`), compute the derived
divisor into a dedicated variable or safe math type (`FX_SAFE_*`) and check that
computed value for zero directly. Do not check the base variable against
`std::numeric_limits<...>::max()` to indirectly guard against subsequent divisor
overflow.

**Why.** Checking `base == std::numeric_limits<...>::max()` to prevent overflow
in a subsequent `base + 1` divisor is indirect and obscures intent. Computing
the derived divisor explicitly and checking if it is zero makes the
divide-by-zero guard self-documenting and avoids duplicating arithmetic
expressions across call sites.

## Examples

Bad:

```cpp
const uint32_t row_size =
    fxge::CalculatePitch8(BitsPerComponent, Colors, Columns).value_or(0);
if (row_size == 0 || row_size == std::numeric_limits<uint32_t>::max()) {
  return false;
}
const uint32_t row_count = (*data_size + row_size) / (row_size + 1);
```

Good:

```cpp
const uint32_t row_size =
    fxge::CalculatePitch8(BitsPerComponent, Colors, Columns).value_or(0);
if (row_size == 0) {
  return false;
}

const uint32_t src_row_size = row_size + 1;
if (src_row_size == 0) {
  // Avoid divide by 0.
  return false;
}
const uint32_t row_count = (*data_size + row_size) / src_row_size;
```
