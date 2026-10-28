---
name: pdfium/align-predicate-naming-and-polarity-across-sibling-helpers
description: When defining families of boolean predicate helper functions in a module, align their naming and return polarity instead of mixing positive and negative checks
rubric: readability
severity: should_fix
---

**Rule.** When defining or refactoring a family of boolean predicate helpers
(such as bounds, range, or validation checks) within a module or class, align
their naming conventions and return polarity (consistently returning true for
the positive condition or true for the error/out-of-bounds condition). Do not
mix inverted polarities across sibling helpers performing analogous checks.

**Why.** Inconsistent boolean polarity across related predicate helpers forces
callers to alternate between positive and negated conditions, increasing
cognitive overhead and leading to inverted boolean logic bugs at call sites.

## Examples

Bad:

```cpp
// Inconsistent polarity among sibling bounds-checking helpers:
bool IsColorIndexOutOfBounds(uint8_t index, const DIB_COMP_DATA& comp_datum);
bool IsPixelInColorKeyRange(pdfium::span<const uint8_t> src_line, ...);

// Call sites mix negated and non-negated checks:
if (IsColorIndexOutOfBounds(index, comp_datum)) { ... }
if (!IsPixelInColorKeyRange(src_line, ...)) { ... }
```

Good:

```cpp
// Consistent negative/out-of-bounds polarity across sibling helpers:
bool IsColorIndexOutOfBounds(uint8_t index, const DIB_COMP_DATA& comp_datum);
bool IsPixelColorKeyRangeOutOfBounds(pdfium::span<const uint8_t> src_line, ...);

// Call sites use uniform condition checks:
if (IsColorIndexOutOfBounds(index, comp_datum)) { ... }
if (IsPixelColorKeyRangeOutOfBounds(src_line, ...)) { ... }
```
