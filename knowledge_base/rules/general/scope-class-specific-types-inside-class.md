---
name: pdfium/scope-class-specific-types-inside-class
description: When defining helper structs, enums, bitflags, or return types specific to a class, nest them inside the class and omit redundant prefixes
rubric: readability
severity: should_fix
---

**Rule.** Nest helper structs, enums, enum classes, bitflags, type aliases, and
parameter or return structs inside their enclosing class or struct definition
(e.g., `CPWL_Wnd::Styles`, `CPDF_Action::Type`, or `CPVT_WordInfo::Direction`)
when they are tightly coupled to or specifically associated with that class.
Simplify the nested type and enumerator names to omit redundant outer class,
struct, or method prefixes (e.g., use `Direction` instead of
`CPVT_WordDirection`, `Styles` instead of `PStyles`, and `StartResult` instead
of `StartDIBitsResult`). Additionally, place implementation-only helper types in
the `private` or `protected` section of the enclosing class.

**Why.** Declaring class-specific helper types, enums, and bitflags at namespace
or global scope pollutes header namespaces across translation units, increases
coupling ambiguity, and risks identifier collisions. Nesting these types scopes
them within their owning abstraction, clarifies class relationships, and allows
concise, uncluttered type and enumerator names without redundant prefix
repetition.

## Examples

Bad:

```cpp
// Bad: Standalone enums and structs at namespace scope with redundant class prefixes:
enum class PStyles : uint32_t {
  kPwsBorder = 0x40000000L,
  kPwsBackground = 0x20000000L,
};

enum class CPVT_WordDirection {
  kLeftToRight = 1,
  kRightToLeft = -1,
};

struct StartDIBitsResult {
  // ...
};

class CPWL_Wnd {
 public:
  void SetStyle(PStyles style);
};

class RenderDeviceDriverIface {
 public:
  virtual StartDIBitsResult StartDIBits(...);
};
```

Good:

```cpp
// Good: Nested within enclosing classes/structs with simplified names:
class CPWL_Wnd {
 public:
  enum class Styles : uint32_t {
    kWindowBorder = 0x40000000L,
    kWindowBackground = 0x20000000L,
  };

  void SetStyle(Styles style);
};

struct CPVT_WordInfo {
  enum class Direction {
    kLeftToRight = 1,
    kRightToLeft = -1,
  };

  Direction direction;
};

class RenderDeviceDriverIface {
 public:
  struct StartResult {
    // ...
  };

  virtual StartResult StartDIBits(...);
};
```
