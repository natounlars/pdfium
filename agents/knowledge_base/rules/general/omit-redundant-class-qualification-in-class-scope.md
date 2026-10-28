---
name: pdfium/omit-redundant-class-qualification-in-class-scope
description: When referencing nested types, enums, structs, aliases, or inherited members within class or derived class scope, omit redundant class qualifiers
rubric: readability
severity: should_fix
---

**Rule.** Do not qualify nested types, structs, enums, enumerators, type
aliases, static constants, or inherited members with their enclosing class or
base class name (`EnclosingClass::` or `BaseClass::`) when referencing them
within that class's own definition, member declarations, or derived class scope.
Rely on unqualified name lookup for symbols already visible in class scope,
reserving explicit qualification strictly for resolving ambiguities across
multiple base classes or disambiguating shadowed members.

**Why.** Inside a class definition or derived class scope, all nested types,
enums, and inherited base class members are directly visible through C++ name
lookup. Explicitly prefixing them with `EnclosingClass::` or `BaseClass::`
introduces redundant visual noise, bloats method signatures and field
declarations, and impairs readability without providing semantic value.

## Examples

Bad:

```cpp
// Enclosing class scope: redundant EnclosingClass:: qualification
class CPWL_Wnd {
 public:
  enum class Styles : uint32_t { kWindowBorder = 1 << 0 };
  struct Node { int id; };

  bool HasFlag(Mask<CPWL_Wnd::Styles> flags) const;
  void ProcessNode(const CPWL_Wnd::Node& node);
 private:
  Mask<CPWL_Wnd::Styles> styles_;
};

// Derived class scope: redundant BaseClass:: qualification
void CPWL_ScrollBar::OnCreate() {
  if (HasFlag(CPWL_Wnd::Styles::kWindowBorder)) {
    SetState(CPWL_Wnd::kDefaultState);
  }
}
```

Good:

```cpp
// Enclosing class scope: omit redundant class qualification
class CPWL_Wnd {
 public:
  enum class Styles : uint32_t { kWindowBorder = 1 << 0 };
  struct Node { int id; };

  bool HasFlag(Mask<Styles> flags) const;
  void ProcessNode(const Node& node);
 private:
  Mask<Styles> styles_;
};

// Derived class scope: omit redundant BaseClass:: qualification
void CPWL_ScrollBar::OnCreate() {
  if (HasFlag(Styles::kWindowBorder)) {
    SetState(kDefaultState);
  }
}
```
