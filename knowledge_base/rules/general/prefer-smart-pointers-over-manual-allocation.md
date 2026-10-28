---
name: pdfium/prefer-smart-pointers-over-manual-allocation
description: When dynamically allocating structs, records, or objects, use std::make_unique<T>() and std::unique_ptr<T> instead of C-style allocation (like malloc or calloc) and manual free
rubric: safety
severity: should_fix
---

**Rule.** When dynamically allocating structs, records, or objects, use
`std::make_unique<T>()` and `std::unique_ptr<T>` rather than manual C-style
allocation functions (such as `malloc`, `calloc`, or `ft_scalloc`) and explicit
`free` calls. Leverage RAII smart pointers to guarantee automatic cleanup on all
return paths and make lifetime and ownership explicit.

**Why.** Manual C-style memory allocation and deallocation is error-prone and
easily leads to memory leaks or use-after-free bugs when early returns or error
branches are encountered. Smart pointers like `std::unique_ptr` enforce single
ownership and automatic resource cleanup via RAII.

## Examples

Bad:

```cpp
// BAD: Manual C-style allocation and manual cleanup on error paths.
FXFT_StreamRec* ft_stream =
    static_cast<FXFT_StreamRec*>(ft_scalloc(sizeof(FXFT_StreamRec), 1));
if (!LoadFace(ft_stream)) {
  ft_sfree(ft_stream);
  return nullptr;
}
```

Good:

```cpp
// GOOD: Use std::make_unique for RAII management and automatic cleanup.
auto ft_stream = std::make_unique<FXFT_StreamRec>();
if (!LoadFace(ft_stream.get())) {
  return nullptr;
}
return ft_stream;
```
