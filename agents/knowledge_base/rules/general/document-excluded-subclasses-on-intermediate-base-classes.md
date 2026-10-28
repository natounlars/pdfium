---
name: pdfium/document-excluded-subclasses-on-intermediate-base-classes
description: When introducing or documenting an intermediate base class that groups a subset of subclasses, explicitly note any excluded sibling subclasses or exceptions
rubric: readability
severity: nit
---

**Rule.** When documenting an intermediate base class introduced to group or
partition a subset of subclasses under a common ancestor, explicitly document
any known sibling subclasses or taxonomic exceptions that do not inherit from
it. State why those exceptions are excluded or what non-participating types
exist.

**Why.** Partitioning an inheritance hierarchy with an intermediate base class
leaves readers unsure whether all derived classes participate or if specific
variants are intentionally excluded. Explicitly documenting non-participating
sibling classes clarifies taxonomy and design intent without forcing maintainers
to search the codebase to identify exceptions.

## Examples

Bad:

```cpp
// Base class for simple fonts backed by a font face (e.g. Type1, TrueType).
class CPDF_FaceBasedSimpleFont : public CPDF_SimpleFont {
 public:
  // ...
};
```

Good:

```cpp
// Base class for simple fonts backed by a font face (e.g. Type1, TrueType).
// Note that Type3 fonts are the only non-face based simple font.
class CPDF_FaceBasedSimpleFont : public CPDF_SimpleFont {
 public:
  // ...
};
```
