---
name: pdfium/group-domain-types-in-nested-namespace
description: When organizing domain-specific enums, types, and helper functions, place all types within the dedicated nested namespace rather than the outer namespace
rubric: readability
severity: should_fix
---

**Rule.** Place domain-specific enums, structs, and helper functions together
within their dedicated nested namespace (e.g. pdfium::unicode) rather than
declaring the types in the outer enclosing namespace. If types need to be
accessible from the outer namespace, provide explicit using aliases at the end
of the header.

**Why.** Declaring domain types in the outer namespace while placing
corresponding functions in a nested namespace splits related declarations and
clutters the enclosing namespace. Grouping them inside the nested namespace
keeps the domain API coherent and encapsulated.

## Examples

Bad:

```cpp
namespace pdfium {

enum class BidiClass : uint8_t {
  kON = 0,
  kL = 1,
};

namespace unicode {
BidiClass GetBidiClass(wchar_t wch);
}  // namespace unicode
}  // namespace pdfium
```

Good:

```cpp
namespace pdfium {
namespace unicode {

enum class BidiClass : uint8_t {
  kON = 0,
  kL = 1,
};

BidiClass GetBidiClass(wchar_t wch);

}  // namespace unicode
}  // namespace pdfium

using pdfium::unicode::BidiClass;
```
