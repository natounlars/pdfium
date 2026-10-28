---
name: pdfium/avoid-redundant-initialization-before-exhaustive-branching
description: Avoid dummy or redundant default initialization (= nullptr, = 0, = false) when declaring variables immediately before exhaustive if/else or switch blocks
rubric: readability
severity: nit
---

**Rule.** Do not initialize a local variable with a dummy or redundant default
value (such as `= nullptr`, `= 0`, `= false`, or `={}`) when declared
immediately before an exhaustive `if`/`else` construct or `switch` statement
that unconditionally assigns to it across all reachable paths or handles
unreachable cases with `NOTREACHED()`. Either declare the variable uninitialized
before the branching construct so compiler uninitialized-use warnings and static
analysis can flag missing cases, or initialize it directly using a ternary
operator.

**Why.** Dummy initializers that are unconditionally overwritten across all
execution paths create dead stores, add visual noise, and misleadingly suggest a
default fallback state. Leaving the variable uninitialized allows compilers and
static analysis tools to verify exhaustive assignment and detect unhandled
switch cases or omitted branches.

## Examples

Bad:

```cpp
// Bad (if/else): Redundant nullptr initialization before exhaustive branches
CFX_RenderDevice* device = nullptr;
if (existing_device) {
  device = existing_device;
} else {
  device = &new_device;
}

// Bad (switch): Dummy initialization suppresses unhandled case warnings
int components_count = 0;
switch (libpng_color_type) {
  case PNG_COLOR_TYPE_GRAY:
    components_count = 1;
    break;
  case PNG_COLOR_TYPE_RGB:
    components_count = 3;
    break;
  default:
    NOTREACHED();
}
```

Good:

```cpp
// Good (if/else): Uninitialized declaration or ternary operator
CFX_RenderDevice* device;
if (existing_device) {
  device = existing_device;
} else {
  device = &new_device;
}
// Or: CFX_RenderDevice* device = existing_device ? existing_device : &new_device;

// Good (switch): Uninitialized declaration allows compiler checking
int components_count;
switch (libpng_color_type) {
  case PNG_COLOR_TYPE_GRAY:
    components_count = 1;
    break;
  case PNG_COLOR_TYPE_RGB:
    components_count = 3;
    break;
  default:
    NOTREACHED();
}
```
