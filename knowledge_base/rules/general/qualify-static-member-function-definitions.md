---
name: pdfium/qualify-static-member-function-definitions
description: When defining static member functions out of line in source files, qualify the definition with the enclosing class name (`ClassName::MethodName`) instead of defining an unqualified free function.
rubric: correctness
severity: blocking
---

**Rule.** When defining static member functions out of line in source files
(typically annotated with `// static`), qualify the function name with the
enclosing class name (`ClassName::MethodName()`). Never omit the class
qualification, as an unqualified definition creates an unintended free function
in the translation unit and leaves the declared static member function
undefined, leading to linker errors.

**Why.** In C++, out-of-line member function definitions require explicit class
qualification. Because static member functions do not access `this` or instance
members, an unqualified definition compiles as a valid free function if there
are no local callers, silently leaving the class member unimplemented and
causing link errors when called elsewhere.

## Examples

Bad:

```cpp
// static
bool SkiaIsDefaultRenderer() {
  return true;
}
```

Good:

```cpp
// static
bool CFX_DefaultRenderDevice::SkiaIsDefaultRenderer() {
  return true;
}
```
