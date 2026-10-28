---
name: pdfium/place-friend-declarations-in-private-section
description: When declaring friend classes or functions, place them unconditionally in the private section without public placement, platform guards, or redundant testing comments
rubric: readability
severity: should_fix
---

**Rule.** Place `friend` class and function declarations in the `private:`
section of a class definition—preferably at the top of `private:`—rather than in
`public:` or `protected:`. Keep friend declarations unconditional without
platform or build-flag preprocessor guards (such as `#if BUILDFLAG(...)`), and
omit redundant explanatory comments (such as `// For testing ...` or `// Unit
tests`). Reserve `public:` or `protected:` placement only for friend
declarations that form part of the class's public interface (such as overloaded
operators defined inline).

**Why.** `friend` declarations grant access to class internals and represent
implementation details rather than parts of the public API. Placing them in the
`private:` section keeps the public interface clean and adheres to Chromium and
Google C++ declaration order conventions. In C++, friend declarations are
forward references that do not require the friended class to be compiled or
defined on the current platform, making platform `#if` guards unnecessary
clutter. Furthermore, friending test fixtures is standard and self-explanatory
without redundant comments.

## Examples

Bad:

```cpp
class CFGAS_FontMgr {
 public:
  CFGAS_FontMgr();
  // BAD: Friend declared in public section.
  friend class CFGASFontMgrTest_PublicFriend;

  bool EnumFonts();

 private:
  RetainPtr<CFGAS_GEFont> font_;

  // BAD: Guarded and redundant comment for friend declaration.
#if !BUILDFLAG(IS_WIN)
  // For testing lazy enumeration behavior.
  friend class CFGASFontMgr_LazyEnumeration_Test;
  void EnsureFontsEnumerated();
#endif
};
```

Good:

```cpp
class CFGAS_FontMgr {
 public:
  CFGAS_FontMgr();
  bool EnumFonts();

 private:
  // GOOD: Placed at top of private, unconditional, no redundant comment.
  friend class CFGASFontMgrTest_PublicFriend;
  friend class CFGASFontMgr_LazyEnumeration_Test;

  RetainPtr<CFGAS_GEFont> font_;

#if !BUILDFLAG(IS_WIN)
  void EnsureFontsEnumerated();
#endif
};
```
