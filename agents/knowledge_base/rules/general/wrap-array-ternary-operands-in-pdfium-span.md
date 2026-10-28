---
name: pdfium/wrap-array-ternary-operands-in-pdfium-span
description: When selecting between array operands with a ternary operator, wrap each array in pdfium::span individually instead of wrapping the decayed ternary expression
rubric: readability
severity: should_fix
---

**Rule.** When selecting between fixed-size arrays using a ternary conditional
operator, construct a `pdfium::span` for each array branch (`cond ?
pdfium::span(a) : pdfium::span(b)`) instead of wrapping the entire ternary
expression (`pdfium::span(cond ? a : b)`).

**Why.** Applying a ternary conditional operator directly to raw array operands
causes array-to-pointer decay, losing compile-time size and bounds information.
Wrapping each array operand individually preserves array extent deduction and
avoids ambiguous or invalid pointer decay.

## Examples

Bad:

```cpp
const auto skip_block = pdfium::span(bit ? skip_block_0 : skip_block_1);
```

Good:

```cpp
const auto skip_block = bit ? pdfium::span(skip_block_0) : pdfium::span(skip_block_1);
```
