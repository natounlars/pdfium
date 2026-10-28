---
name: pdfium/teardown-in-reverse-order-of-initialization
description: In library shutdown routines, subsystem uninitialization, and test fixture TearDown methods, destroy resources and modules in reverse order of initialization
rubric: correctness
severity: should_fix
---

**Rule.** In library shutdown routines, subsystem uninitialization functions,
and test fixture TearDown() methods, clean up, reset, and destroy allocated
resources, global caches, and subsystems in the exact reverse order of their
initialization (LIFO). Ensure later-initialized components and dependent
resources are torn down before earlier-initialized dependencies and global
modules they rely upon.

**Why.** Subsystems, caches, and resource handles initialized earlier often
serve as dependencies for components initialized later. Destroying resources and
global modules in reverse order of initialization (LIFO) mirrors standard C++
destructor semantics and prevents use-after-free bugs, dangling pointer access,
or crashes during library shutdown or test teardown.

## Examples

Bad:

```cpp
// Bad: Subsystem globals destroyed in arbitrary order or before dependent objects.
void DestroyLibrary() {
  CFX_GlyphCache::DestroyGlobals();
  CPDFXFA_ModuleDestroy();
}

void MyFixture::TearDown() {
#if defined(_SKIA_SUPPORT_)
  CFX_GlyphCache::DestroyGlobals();
#endif
  text_out_.reset();
  font_.Reset();
  device_.reset();
  bitmap_.Reset();
}
```

Good:

```cpp
// Good: Destroy modules and resources in exact reverse initialization order (LIFO).
void DestroyLibrary() {
  CPDFXFA_ModuleDestroy();
  CFX_GlyphCache::DestroyGlobals();
}

void MyFixture::TearDown() {
  text_out_.reset();
  font_.Reset();
  device_.reset();
  bitmap_.Reset();
#if defined(_SKIA_SUPPORT_)
  CFX_GlyphCache::DestroyGlobals();
#endif
}
```
