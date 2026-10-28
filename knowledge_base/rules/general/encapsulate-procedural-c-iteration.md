---
name: pdfium/encapsulate-procedural-c-iteration
description: When wrapping procedural C library iteration APIs, encapsulate the step-by-step traversal internally and expose idiomatic C++ containers or iterators instead of 1:1 GetFirst/GetNext methods
rubric: design
severity: should_fix
---

**Rule.** When designing C++ wrapper classes around procedural C libraries (such
as FreeType, LCMS, or libpng), avoid exposing 1:1 procedural step-iteration
methods like `GetFirst...()` and `GetNext...()`. Encapsulate the loop, sentinel
checks, and traversal inside the wrapper method, and return an idiomatic C++
container (such as `std::vector`) or provide standard C++ iterators.

**Why.** Mirroring procedural C iteration APIs leaks low-level traversal
details, forces every call site to duplicate loop boilerplate and sentinel
termination checks, and increases the likelihood of iteration bugs.
Encapsulating the traversal in the wrapper simplifies caller code and provides
type-safe, bounds-checked container access.

## Examples

Bad:

```cpp
class CFX_Face {
 public:
  // Anti-pattern: Leaking procedural C iteration into C++ class interface.
  CharCodeAndIndex GetFirstCharCodeAndIndex();
  CharCodeAndIndex GetNextCharCodeAndIndex(uint32_t char_code);
};
```

Good:

```cpp
class CFX_Face {
 public:
  // Idiomatic C++: Encapsulates C library iteration and returns a container.
  std::vector<CharCodeAndIndex> GetCharCodesAndIndices(char32_t max_char);
};
```
