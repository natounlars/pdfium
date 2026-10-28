---
name: pdfium/omit-boilerplate-constructors-for-aggregate-structs
description: When defining simple data-holder structs with all public fields, omit boilerplate constructors that merely perform one-to-one member initialization and prefer aggregate initialization
rubric: readability
severity: nit
---

**Rule.** Prefer defining simple data-holding structs as pure aggregates without
explicit constructors when construction only performs one-to-one member
initialization. Rely on default aggregate and brace initialization instead of
writing boilerplate constructor declarations and member initializer lists.

**Why.** Explicit constructors that only mirror public data members add
unnecessary boilerplate, increase maintenance churn when members change, and
inhibit aggregate initialization features like designated initializers.

## Examples

Bad:

```cpp
struct CPWL_Dash {
  CPWL_Dash(int32_t dash, int32_t gap, int32_t phase)
      : nDash(dash), nGap(gap), nPhase(phase) {}

  int32_t nDash;
  int32_t nGap;
  int32_t nPhase;
};
```

Good:

```cpp
struct CPWL_Dash {
  int32_t nDash;
  int32_t nGap;
  int32_t nPhase;
};
```
