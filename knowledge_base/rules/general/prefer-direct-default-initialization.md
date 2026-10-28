---
name: pdfium/prefer-direct-default-initialization
description: When declaring or constructing local variables of an explicitly named type, use direct syntax (`Type var;` or `Type var(...)`) rather than `auto var = Type(...)`
rubric: readability
severity: nit
---

**Rule.** Declare local variables directly using `Type var;` for default
construction or `Type var(...)` for parameterized construction, rather than
redundant auto assignment syntax like `auto var = Type();` or `auto var =
Type(...)`.

**Why.** Direct declaration and initialization eliminate redundant syntax, make
variable types immediately visible at the declaration site, and avoid
unnecessary temporary construction or verbose auto-assignment expressions.

## Examples

Bad:

```cpp
// Default initialization
auto sampling_options = FXDIB_ResampleOptions();
auto matrix = CFX_Matrix{};

// Parameterized construction
auto name = std::string(font->postscript_name());
```

Good:

```cpp
// Default initialization
FXDIB_ResampleOptions sampling_options;
CFX_Matrix matrix;

// Parameterized construction
std::string name(font->postscript_name());
```
