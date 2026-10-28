---
name: pdfium/prefer-switch-over-if-else-chains
description: When branching on multiple discrete constant values such as enum members, characters, or integers, prefer a switch statement over chained or repeated if-else equality comparisons
rubric: readability
severity: nit
---

**Rule.** Prefer using a `switch` statement instead of chained `if`/`else if` or
repeated `if (var == constant)` equality checks when branching on multiple
discrete constant values (such as enum values, character literals, or integer
constants) of a single variable or expression. Group nested or case-specific
handling cleanly under their respective `case` labels.

**Why.** A `switch` statement clearly conveys multi-way branching on a single
variable, groups related logic under each case label, eliminates repetitive
equality comparisons, improves readability, enables compiler exhaustiveness
checks for enum types, and helps the compiler generate optimized jump tables.

## Examples

Bad:

```cpp
// Variant 1: Chained comparisons on character or integer constants
if (c == '/') {
  return HandleName();
} else if (c == '<' || c == '>') {
  return HandleAngleBrackets();
} else if (c == '(') {
  return HandleParentheses();
} else {
  return HandleDefault();
}

// Variant 2: Repeated equality checks across enum enumerators
if (dest_format == FXDIB_Format::kArgb && GetFormat() == FXDIB_Format::kRgb32) {
  CompositeArgbToRgb32();
}
if (dest_format == FXDIB_Format::kArgbPremul && GetFormat() == FXDIB_Format::kRgb32) {
  CompositeArgbPremulToRgb32();
}
```

Good:

```cpp
// Variant 1: Switch over character or integer constants
switch (c) {
  case '/':
    return HandleName();
  case '<':
  case '>':
    return HandleAngleBrackets();
  case '(':
    return HandleParentheses();
  default:
    return HandleDefault();
}

// Variant 2: Switch over enum with case-specific nested handling
switch (dest_format) {
  case FXDIB_Format::kArgb:
    if (GetFormat() == FXDIB_Format::kRgb32) {
      CompositeArgbToRgb32();
    }
    break;
  case FXDIB_Format::kArgbPremul:
    if (GetFormat() == FXDIB_Format::kRgb32) {
      CompositeArgbPremulToRgb32();
    }
    break;
  default:
    break;
}
```
