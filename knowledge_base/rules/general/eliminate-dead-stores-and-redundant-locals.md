---
name: pdfium/eliminate-dead-stores-and-redundant-locals
description: When refactoring functions or removing out-parameters, eliminate dead store assignments prior to returning and inline single-use local variables
rubric: readability
severity: nit
---

**Rule.** When refactoring functions to return values or eliminating
out-parameters, remove dead store assignments that reset local variables
immediately prior to returning or bailing out (such as resetting an error value
before returning false). Additionally, eliminate single-use intermediate local
variables that only existed to back the former out-parameter and use expressions
directly in conditions or return statements.

**Why.** Resetting a local variable right before returning or exiting scope has
no observable effect and leaves confusing dead code. Eliminating dead stores and
unnecessary single-use local variables reduces mutable state and simplifies
function logic.

## Examples

Bad:

```cpp
int32_t millisecond = FXSYS_atoi(subseconds);
if (millisecond >= 1000) {
  millisecond = 0;  // Dead store left over from former out-parameter logic.
  return false;
}
```

Good:

```cpp
if (FXSYS_atoi(subseconds) >= 1000) {
  return false;
}
```
