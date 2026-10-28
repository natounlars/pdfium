---
name: pdfium/eliminate-tautological-comparisons
description: When refactoring conditionals or substituting expressions, eliminate tautological self-comparisons like x == x and simplify or remove the redundant check
rubric: readability
severity: nit
---

**Rule.** Do not leave tautological comparisons (such as x == x or x != x) in
conditional statements, assertions, or loop guards after refactoring or
substituting expressions. Remove the redundant comparison entirely or simplify
the boolean expression to reflect the actual intended condition.

**Why.** Mechanical refactoring or API replacements can turn previously
meaningful comparisons into redundant self-comparisons that evaluate
unconditionally to true or false. Leaving tautological checks obscures developer
intent, clutters boolean logic, and creates confusing dead code.

## Examples

Bad:

```cpp
// info.Holder() was replaced with info.This(), leaving a self-comparison:
if (info.This() == info.This() && pClassDescriptor->name) {
  return pClassDescriptor;
}
```

Good:

```cpp
// Remove the tautological comparison and keep only the meaningful condition:
if (pClassDescriptor->name) {
  return pClassDescriptor;
}
```
