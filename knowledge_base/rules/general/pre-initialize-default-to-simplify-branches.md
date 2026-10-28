---
name: pdfium/pre-initialize-default-to-simplify-branches
description: When assigning a default fallback in conditional logic, initialize the local variable at declaration and guard the non-default computation with an if statement rather than if-else.
rubric: readability
severity: nit
---

**Rule.** Prefer initializing a local variable to its default or fallback value
at declaration and guarding the non-default computation in an if block, rather
than using an if-else construct where one branch only assigns the default value.
Invert the condition if necessary to eliminate the redundant else branch.

**Why.** Pre-initializing a variable to its default value and guarding the
non-default computation eliminates redundant else branches, simplifies control
flow, and ensures the variable is safely initialized at declaration.

## Examples

Bad:

```cpp
int value;
if (use_fallback && ShouldFallback()) {
  value = 0;
} else {
  value = ComputeComplexValue();
}
```

Good:

```cpp
int value = 0;
if (!use_fallback || !ShouldFallback()) {
  value = ComputeComplexValue();
}
```
