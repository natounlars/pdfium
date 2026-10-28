---
name: pdfium/simplify-redundant-boolean-or-conjuncts
description: When writing logical OR expressions containing redundant terms like `!A || (A && B)` or `A || (!A && B)`, simplify them to `!A || B` or `A || B`
rubric: readability
severity: nit
---

**Rule.** Simplify redundant boolean expressions of the form `!A || (A && B)` to
`!A || B`, and symmetrically `A || (!A && B)` to `A || B`. In short-circuiting
logical OR operations where the first term is already checked, re-evaluating the
negated term inside the second conjunction is redundant.

**Why.** Due to short-circuit evaluation, the right-hand operand of `||` is only
evaluated when the left-hand condition evaluates to false. Testing the opposing
boolean condition again in the right conjunct adds dead logic, increases
expression complexity, and reduces readability.

## Examples

Bad:

```cpp
// Redundant check of `is_insert_undo_clear` in right conjunct
if (!is_insert_undo_clear || (is_insert_undo_clear && text.IsEmpty())) {
  undo_.GetLastAddItem()->set_undo_remaining(2);
}
```

Good:

```cpp
// Simplified logical expression
if (!is_insert_undo_clear || text.IsEmpty()) {
  undo_.GetLastAddItem()->set_undo_remaining(2);
}
```
