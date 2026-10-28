---
name: pdfium/template-custom-allocator-container-aliases
description: When defining type aliases for standard containers using custom allocators, define an alias template for any element type rather than type-specific aliases
rubric: readability
severity: should_fix
---

**Rule.** When defining aliases for standard library containers with custom
allocators (such as FxAllocAllocator), define an alias template (e.g. template
<typename T> using DataVector = std::vector<T, FxAllocAllocator<T>>;) rather
than type-specific aliases (such as DataVectorUint8).

**Why.** Defining container aliases as alias templates ensures they can be
reused uniformly across all element types throughout the codebase without
duplicating alias definitions for each type.

## Examples

Bad:

```cpp
// Monomorphic type-specific alias cannot be reused for other element types.
using DataVectorUint8 = std::vector<uint8_t, FxAllocAllocator<uint8_t>>;
```

Good:

```cpp
// Template alias allows uniform reuse across all element types.
template <typename T>
using DataVector = std::vector<T, FxAllocAllocator<T>>;
```
