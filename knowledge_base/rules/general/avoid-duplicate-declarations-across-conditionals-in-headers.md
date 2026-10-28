---
name: pdfium/avoid-duplicate-declarations-across-conditionals-in-headers
description: 'When a member function''s implementation varies across preprocessor conditionals in headers, declare it once and move the #if/#else logic to the .cpp file'
rubric: readability
severity: should_fix
---

**Rule.** Do not duplicate member function or method declarations across
`#if`/`#else` conditional compilation blocks in header files when the method
signature is identical. Declare the function once unconditionally in the `.h`
header file, and place the `#if`/`#else` preprocessor branching inside the
method definition in the corresponding `.cpp` source file.

**Why.** Duplicating function declarations across preprocessor conditionals in
header files clutters the class interface, exposes build-configuration branching
to clients, and increases maintenance overhead. Declaring the function once and
moving the conditional logic to the source file cleanly encapsulates
implementation details and keeps headers concise.

## Examples

Bad:

```cpp
// In header (.h):
class CFX_DefaultRenderDevice {
 public:
#if defined(_SKIA_SUPPORT_) || defined(_SKIA_SUPPORT_PATHS_)
  static bool SkiaIsDefaultRenderer() { return true; }
#else
  static bool SkiaIsDefaultRenderer() { return false; }
#endif
};
```

Good:

```cpp
// In header (.h):
class CFX_DefaultRenderDevice {
 public:
  static bool SkiaIsDefaultRenderer();
};

// In source file (.cpp):
bool CFX_DefaultRenderDevice::SkiaIsDefaultRenderer() {
#if defined(_SKIA_SUPPORT_) || defined(_SKIA_SUPPORT_PATHS_)
  return true;
#else
  return false;
#endif
}
```
