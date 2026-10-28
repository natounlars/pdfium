---
name: pdfium/order-switch-cases-by-enum-declaration
description: Order switch case labels consistently by matching the enum declaration order from the defining header or sorting constant cases alphabetically
rubric: readability
severity: should_fix
---

**Rule.** When writing switch statements over enum values or constants
(including grouped fallthrough cases), order case labels predictably rather than
arbitrarily. Order enum case labels to match the declaration order of the
enumerators in their defining header. For flat constant lists (e.g.,
FPDF_ANNOT_*) or enum cases where declaration order does not apply or evaluation
order does not matter, keep case labels sorted alphabetically, and insert new
cases in alphabetical order rather than appending them at the end.

**Why.** Deterministic ordering (matching enum declaration order or alphabetical
sorting) makes multi-case statements easier to scan, navigate, and audit for
missing or duplicate entries, while keeping control flow structured consistently
across call sites.

## Examples

Bad:

```cpp
// Bad: Enum cases not matching header declaration order
switch (pdfium::unicode::GetBidiClass(wch)) {
  case BidiClass::kES:
  case BidiClass::kEN:
  case BidiClass::kCS:
    direction = Direction::kLeftWeak;
    break;
}

// Bad: Constant cases not sorted alphabetically
switch (subtype) {
  case FPDF_ANNOT_UNDERLINE:
  case FPDF_ANNOT_CIRCLE:
    return true;
}
```

Good:

```cpp
// Good: Enum cases ordered matching header declaration order
switch (pdfium::unicode::GetBidiClass(wch)) {
  case BidiClass::kEN:
  case BidiClass::kCS:
  case BidiClass::kES:
    direction = Direction::kLeftWeak;
    break;
}

// Good: Constant cases sorted alphabetically
switch (subtype) {
  case FPDF_ANNOT_CIRCLE:
  case FPDF_ANNOT_UNDERLINE:
    return true;
}
```
