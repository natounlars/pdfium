---
name: pdfium/group-conditional-method-definitions-and-match-header-order
description: When implementing conditionally compiled member functions in source files, group definitions into existing preprocessor blocks and match header declaration order
rubric: readability
severity: nit
---

**Rule.** When defining conditionally compiled member functions in source files,
consolidate definitions that share the same `#if` or `#ifdef` condition into
existing preprocessor blocks rather than introducing fragmented, separate
blocks. Within each conditional block, order member function definitions to
match the sequence of their declarations in the header.

**Why.** Consolidating conditionally compiled method definitions minimizes
preprocessor boilerplate and clutter. Maintaining consistent ordering between
header declarations and source definitions makes methods easier to locate and
verify across the class interface.

## Examples

Bad:

```cpp
#if defined(PDF_USE_SKIA)
bool CFX_RenderDevice::SetBitsWithMask(...) { ... }
bool CFX_RenderDevice::SyncInternalBitmaps() { ... }
#endif

// ... other methods ...

#if defined(PDF_USE_SKIA)
bool CFX_RenderDevice::DrawShading(...) { ... }
#endif
```

Good:

```cpp
#if defined(PDF_USE_SKIA)
bool CFX_RenderDevice::DrawShading(...) { ... }
bool CFX_RenderDevice::SetBitsWithMask(...) { ... }
bool CFX_RenderDevice::SyncInternalBitmaps() { ... }
#endif
```
