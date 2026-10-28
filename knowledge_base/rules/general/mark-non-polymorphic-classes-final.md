---
name: pdfium/mark-non-polymorphic-classes-final
description: When defining classes that are not designed for inheritance and have non-virtual destructors, mark the class declaration final
rubric: readability
severity: should_fix
---

**Rule.** Mark classes that are not designed for inheritance and have a
non-virtual destructor as `final`. Do not omit `final` on leaf classes or
standalone concrete classes that lack virtual destructors.

**Why.** If a class with a non-virtual destructor is subclassed, deleting an
instance of the derived class via a pointer to the base class causes undefined
behavior and resource leaks. Marking classes `final` prevents unintended
inheritance at compile time and clarifies design intent.

## Examples

Bad:

```cpp
class CFX_BidiResolver {
 public:
  ~CFX_BidiResolver();
};
```

Good:

```cpp
class CFX_BidiResolver final {
 public:
  ~CFX_BidiResolver();
};
```
