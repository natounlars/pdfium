---
name: pdfium/no-assignment-expressions-in-braced-array-initializers
description: When initializing fixed-size arrays or std::array with braced initializer lists, supply element values directly instead of writing assignment expressions like arr[i] = expr
rubric: readability
severity: should_fix
---

**Rule.** When initializing fixed-size C-style arrays or std::array instances
using braced initializer lists (`= { ... }`), provide the element initialization
expressions directly. Do not include array assignment expressions (such as
`arr[0] = val`) inside the braces.

**Why.** In C++, braced aggregate initialization initializes elements in order
from the listed expressions. Writing assignment expressions like `arr[0] = val`
inside the initializer list is redundant, confusing, and attempts to assign to
array elements during their aggregate initialization rather than passing the
direct value.

## Examples

Bad:

```cpp
CoonColor tempColors[2] = {
    tempColors[0] = patch.patch_colors[flag],
    tempColors[1] = patch.patch_colors[(flag + 1) % 4]};
```

Good:

```cpp
CoonColor tempColors[2] = {
    patch.patch_colors[flag],
    patch.patch_colors[(flag + 1) % 4]};
```
