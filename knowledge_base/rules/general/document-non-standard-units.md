---
name: pdfium/document-non-standard-units
description: When defining helpers, accessors, or constants returning values in non-standard units or element counts, add a comment documenting the exact unit
rubric: readability
severity: nit
---

**Rule.** When defining helper methods, accessors, variables, or constants that
compute or return values in non-standard units or element representations (such
as strides or offsets measured in uint32_t elements or words rather than bytes),
add a doc comment explicitly specifying the unit. Clearly state the unit type or
element scale so callers do not assume conventional byte or millisecond
representations.

**Why.** Buffer dimensions, strides, and memory offsets are conventionally
measured in bytes. When accessors or calculations return quantities scaled by
multi-byte elements or non-standard units without documentation, callers can
easily mistake the return value for a byte count and cause buffer overflows,
misaligned offsets, or sizing bugs.

## Examples

Bad:

```cpp
// Bad: Helper returns stride in 32-bit elements without documenting the unit.
uint32_t stride32() const {
  return stride_ / 4;
}
```

Good:

```cpp
// Good: Comment explicitly states the return value is in terms of uint32_t elements.
// Returns stride in terms of number of uint32_t.
uint32_t stride32() const {
  return stride_ / 4;
}
```
