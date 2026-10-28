---
name: pdfium/combine-redundant-filtering-switches
description: When filtering and dispatching values across sequential switch statements on the same variable, combine them into a single switch with a default case
rubric: readability
severity: nit
---

**Rule.** When filtering and processing values across sequential switch
statements operating on the same variable, combine them into a single switch
statement with a default case. Avoid separate pre-filtering switch blocks that
reject unhandled cases immediately before dispatching the accepted cases in a
second switch.

**Why.** Splitting filtering and dispatch into separate sequential switch
statements duplicates case enumerations, obscures control flow, and can render
the default branch of the subsequent switch statement unreachable dead code.
Consolidating into a single switch with a fallback default case streamlines
execution and eliminates dead code.

## Examples

Bad:

```cpp
switch (key_code) {
  default:
    return false;
  case VKEY_DELETE:
  case VKEY_UP:
    break;
}

switch (key_code) {
  case VKEY_DELETE:
    Delete();
    return true;
  case VKEY_UP:
    OnKeyUp();
    return true;
  default:
    break;
}
return ret;
```

Good:

```cpp
switch (key_code) {
  case VKEY_DELETE:
    Delete();
    return true;
  case VKEY_UP:
    OnKeyUp();
    return true;
  default:
    return false;
}
```
