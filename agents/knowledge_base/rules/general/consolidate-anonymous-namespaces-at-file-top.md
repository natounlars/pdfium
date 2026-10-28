---
name: pdfium/consolidate-anonymous-namespaces-at-file-top
description: When defining file-local helpers or constants in C++ source files, consolidate them into a single top-level anonymous namespace rather than creating multiple separate blocks
rubric: readability
severity: should_fix
---

**Rule.** Consolidate file-local helper functions, types, and constants into a
single anonymous namespace near the top of the source file (following `#include`
directives). Do not introduce fragmented or secondary anonymous namespace blocks
midway through the translation unit; place conditionally compiled helpers inside
`#if` blocks within the existing top-level anonymous namespace.

**Why.** Having a single consolidated anonymous namespace at the top of the
translation unit keeps internal-linkage definitions organized in one predictable
location and prevents fragmented namespace blocks scattered throughout the
implementation file.

## Examples

Bad:

```cpp
// Midway through cfx_renderdevice.cpp:
#if BUILDFLAG(IS_WIN)
namespace {

std::unique_ptr<RenderDeviceDriverIface> CreateDriver(...) {
  // ...
}

}  // namespace
#endif
```

Good:

```cpp
// Near top of cfx_renderdevice.cpp inside existing anonymous namespace:
namespace {

// ...

#if BUILDFLAG(IS_WIN)
std::unique_ptr<RenderDeviceDriverIface> CreateDriver(...) {
  // ...
}
#endif  // BUILDFLAG(IS_WIN)

}  // namespace
```
