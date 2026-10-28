---
name: pdfium/document-bit-width-rationale-when-widening-types
description: When widening integer variables (such as to int64_t) to prevent arithmetic overflow, document the operand bit widths and bounds analysis explaining why the widened type suffices
rubric: readability
severity: nit
---

**Rule.** When widening integer variables to wider types (such as `int64_t` or
`uint64_t`) to prevent arithmetic overflow in multi-term calculations or bit
shifts, document the bit widths of the input operands and the maximum bit
requirement in an explanatory comment. Explicitly state why the chosen widened
type is guaranteed to prevent overflow.

**Why.** Explicitly documenting operand bit widths and bounds analysis makes
safety and correctness invariants verifiable for reviewers and future
maintainers, preventing accidental truncation, signed overflow undefined
behavior, or regressions when operand ranges evolve.

## Examples

Bad:

```cpp
// The >> 8 is an arithmetic shift per spec.
auto mg_int = static_cast<int64_t>(mg);
auto ng_int = static_cast<int64_t>(ng);
int64_t x = (HGX + mg_int * HRY + ng_int * HRX) >> 8;
```

Good:

```cpp
// The >> 8 is an arithmetic shift per spec.
// HGX is 32-bit, HRX / HRY are 16-bit, mg / ng are 32-bit.
// The intermediate sum fits in ~48 bits, so int64_t avoids overflow.
auto mg_int = static_cast<int64_t>(mg);
auto ng_int = static_cast<int64_t>(ng);
int64_t x = (HGX + mg_int * HRY + ng_int * HRX) >> 8;
```
