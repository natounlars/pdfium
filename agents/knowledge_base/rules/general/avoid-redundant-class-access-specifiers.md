---
name: pdfium/avoid-redundant-class-access-specifiers
description: When defining classes or structs, avoid adding redundant access specifiers such as public, protected, or private within the same section or conditional blocks
rubric: readability
severity: nit
---

**Rule.** Do not repeat access specifiers (`public:`, `protected:`, `private:`)
in class or struct definitions when the enclosing section already has that
access level. In particular, avoid re-declaring access specifiers inside
conditionally compiled `#if` blocks unless switching to a different access
level.

**Why.** Redundant access specifiers introduce visual noise and clutter to class
definitions. Relying on the enclosing section's access level keeps class layouts
clean and concise.

## Examples

Bad:

```cpp
class CFX_Face {
 public:
  static RetainPtr<CFX_Face> New();

#if BUILDFLAG(IS_ANDROID) || defined(PDF_ENABLE_XFA)
 public:
  struct FTStreamRecAndFace {
    FXFT_FaceRec* face = nullptr;
  };
#endif
};
```

Good:

```cpp
class CFX_Face {
 public:
  static RetainPtr<CFX_Face> New();

#if BUILDFLAG(IS_ANDROID) || defined(PDF_ENABLE_XFA)
  struct FTStreamRecAndFace {
    FXFT_FaceRec* face = nullptr;
  };
#endif
};
```
