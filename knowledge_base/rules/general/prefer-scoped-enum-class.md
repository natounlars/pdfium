---
name: pdfium/prefer-scoped-enum-class
description: When defining new enumerations, prefer scoped enum class over unscoped enum to avoid leaking enumerator names into the enclosing scope
rubric: readability
severity: should_fix
---

**Rule.** Prefer scoped `enum class` (or `enum struct`) over unscoped `enum`
definitions for new enumerations. Scoped enums prevent enumerators from leaking
into and polluting the enclosing scope, avoiding name collisions for common
identifiers.

**Why.** Unscoped enums export their enumerators directly into the enclosing
namespace or class scope, leading to name collisions with other enums or
constants that share common enumerator names (such as `kUnknown`, `kNone`, or
`kDefault`). Scoped enums keep enumerators safely encapsulated within the type's
scope.

## Examples

Bad:

```cpp
enum CIDSet : uint8_t {
  kUnknown,
  kGB1,
  kCNS1,
};
```

Good:

```cpp
enum class CIDSet : uint8_t {
  kUnknown,
  kGB1,
  kCNS1,
};
```
