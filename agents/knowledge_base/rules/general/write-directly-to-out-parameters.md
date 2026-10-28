---
name: pdfium/write-directly-to-out-parameters
description: When populating an out-parameter buffer or container passed by pointer, write directly to the destination or bind a reference alias rather than copying stack temporaries
rubric: safety
severity: should_fix
---

**Rule.** When populating an out-parameter buffer, array, or container passed by
pointer, write directly into the destination object rather than allocating a
temporary on the stack and copying or assigning it to the dereferenced pointer
on exit. If retaining a distinct local variable name is desired for readability,
bind a reference alias directly to the dereferenced destination pointer (e.g.
`Type& local = *out_ptr;` or `auto& local = *out_ptr;`).

**Why.** Allocating a container or array on the stack and subsequently copying
or assigning it into an out-parameter incurs redundant stack space and an
unnecessary buffer copy. Binding a reference alias or writing directly into the
destination dereference avoids copying while preserving local identifier
readability.

## Examples

Bad:

```cpp
bool FillPalette(std::array<FX_ARGB, kSteps>* output) {
  std::array<FX_ARGB, kSteps> steps;
  for (size_t i = 0; i < kSteps; ++i) {
    steps[i] = ComputeColor(i);
  }
  *output = steps;
  return true;
}
```

Good:

```cpp
bool FillPalette(std::array<FX_ARGB, kSteps>* output) {
  std::array<FX_ARGB, kSteps>& steps = *output;
  for (size_t i = 0; i < kSteps; ++i) {
    steps[i] = ComputeColor(i);
  }
  return true;
}
```
