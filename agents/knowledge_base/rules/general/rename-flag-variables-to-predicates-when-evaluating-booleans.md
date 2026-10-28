---
name: pdfium/rename-flag-variables-to-predicates-when-evaluating-booleans
description: When refactoring flag or mask identifiers into evaluated boolean conditions, update variable names to descriptive predicate phrasing instead of retaining noun names
rubric: readability
severity: should_fix
---

**Rule.** When refactoring flag, mask, or enum lookups into direct boolean
capability queries or conditional expressions, update variable names from noun
or flag identifiers (such as cap_to_check or flag_to_test) to descriptive
boolean predicate names (such as should_fetch_bits or has_capability). Ensure
variable names accurately reflect evaluated boolean decisions rather than stale
representations of flags or masks.

**Why.** Retaining noun or mask variable names after refactoring them to store
boolean evaluation results creates misleading code that obscures variable types
and intent. Descriptive predicate names (e.g. should_*, is_*, has_*) clearly
convey that the variable holds an evaluated boolean condition rather than an
enum or bitmask identifier.

## Examples

Bad:

```cpp
// Variable name suggests an enum or flag identifier rather than a boolean result.
bool cap_to_check = backdrop->IsAlphaFormat()
                        ? device_->RenderCapAlphaOutput()
                        : device_->RenderCapGetBits();
if (cap_to_check) {
  device_->GetDIBits(backdrop, bbox.left, bbox.top);
  return backdrop;
}
```

Good:

```cpp
// Renamed to a descriptive predicate reflecting the evaluated boolean condition.
bool should_fetch_bits = backdrop->IsAlphaFormat()
                             ? device_->RenderCapAlphaOutput()
                             : device_->RenderCapGetBits();
if (should_fetch_bits) {
  device_->GetDIBits(backdrop, bbox.left, bbox.top);
  return backdrop;
}
```
