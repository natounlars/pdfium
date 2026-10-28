---
name: pdfium/prefer-bool-for-binary-predicates-and-outcomes
description: When declaring or defining functions that represent binary predicates, search outcomes, or success flags, use bool instead of int return types
rubric: readability
severity: nit
---

**Rule.** Use `bool` (and return `true`/`false`) instead of `int` (returning
`1`/`0`) for functions and helper methods that represent binary predicates,
search outcomes, validation checks, or success flags. Reserve integer return
types for counts, indices, offsets, or multi-state status codes.

**Why.** Returning `bool` clearly expresses binary outcome semantics in function
signatures and call-site conditionals. Using `int` with `1`/`0` creates
ambiguity with numeric error codes, counts, or indices, and obscures caller
intent.

## Examples

Bad:

```cpp
// BAD: Using int return type and 1/0 for a binary search helper.
int SearchNode(pdfium::span<const uint8_t> span, uint32_t target) {
  if (span.empty()) {
    return 0;
  }
  if (ContainsTarget(span, target)) {
    return 1;
  }
  return 0;
}
```

Good:

```cpp
// GOOD: Using bool return type and true/false for binary outcome.
bool SearchNode(pdfium::span<const uint8_t> span, uint32_t target) {
  if (span.empty()) {
    return false;
  }
  if (ContainsTarget(span, target)) {
    return true;
  }
  return false;
}
```
