---
name: pdfium/omit-empty-braces-on-default-constructed-objects
description: When declaring default-constructed local variables of class types, use standard declaration syntax without empty braces instead of uniform initialization
rubric: readability
severity: nit
---

**Rule.** Do not use empty braces (`{}`) when declaring a default-constructed
local variable or object of a class type. Use standard declaration syntax (`Type
var;`) instead of uniform initialization syntax when the type's default
constructor suffices.

**Why.** In C++, declaring a class object as `Type var;` invokes its default
constructor. Adding empty braces (`Type var{};`) is redundant uniform
initialization syntax that introduces visual noise and violates project style
conventions reserving `{}` for non-default or fallback initialization cases.

## Examples

Bad:

```cpp
CFX_Matrix pivot_rotation_matrix{};
ByteString result_buffer{};
std::vector<int> item_indices{};
```

Good:

```cpp
CFX_Matrix pivot_rotation_matrix;
ByteString result_buffer;
std::vector<int> item_indices;
```
