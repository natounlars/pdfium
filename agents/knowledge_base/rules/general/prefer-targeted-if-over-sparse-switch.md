---
name: pdfium/prefer-targeted-if-over-sparse-switch
description: Prefer if, if-else, or CHECK_EQ over single-case or sparse switch statements when branching on one value or asserting invariants
rubric: readability
severity: should_fix
---

**Rule.** Reserve switch statements for multi-way branching where multiple
distinct values or states execute separate logic. When testing or branching on
only a single matching value or case label:
- If other values are unreachable (e.g., default: NOTREACHED() or lists of unreachable cases), replace the switch with a direct CHECK_EQ() (or CHECK()) assertion on the value and execute or return the case body directly.
- If only a single state or value triggers an action, replace the sparse switch with a targeted if (value == Target) conditional.
- If all other values share a fallback action, replace the single-case switch with a standard if/else statement.

**Why.** A switch statement with only a single active case label introduces
unnecessary indentation, boilerplate case and break labels, and visual clutter.
A direct CHECK_EQ assertion flattens control flow and validates invariants
upfront, while if and if/else conditionals express binary or single-value
branching much more concisely and idiomatically.

## Examples

Bad:

```cpp
// Single-case switch with fallback action
switch (word) {
  case pdfium::ascii::kReturn:
    InsertReturn();
    break;
  default:
    InsertWord(word, charset);
    break;
}

// Single-case or sparse switch with unreachable cases
switch (caps_id) {
  case FXDC_RENDER_CAPS:
    return FXRC_GET_BITS | FXRC_ALPHA_PATH;
  default:
    NOTREACHED();
}
```

Good:

```cpp
// Concise if-else for single-value branching
if (word == pdfium::ascii::kReturn) {
  InsertReturn();
} else {
  InsertWord(word, charset);
}

// Direct assertion flattens control flow
CHECK_EQ(caps_id, FXDC_RENDER_CAPS);
return FXRC_GET_BITS | FXRC_ALPHA_PATH;

// Or targeted if when only one state triggers action:
if (state_ == State::kGotDecoder) {
  StartIncrementalDecode();
}
```
