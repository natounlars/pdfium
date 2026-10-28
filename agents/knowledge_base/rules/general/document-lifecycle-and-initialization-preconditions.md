---
name: pdfium/document-lifecycle-and-initialization-preconditions
description: When declaring functions or registration helpers that depend on global state or module singletons, document initialization order and lifecycle preconditions in header comments
rubric: readability
severity: nit
---

**Rule.** When declaring functions, methods, or registration helpers that depend
on global state, module singletons, or specific initialization ordering,
document those lifecycle preconditions and ordering requirements in header
comments. Clearly specify which modules or singletons must be initialized before
(or after) calling the function.

**Why.** Functions that rely on global state or module singletons (e.g.,
retrieving an instance via a singleton accessor) will fail or crash with
null-pointer dereferences if invoked out of order. Documenting initialization
and lifecycle preconditions at header declarations ensures callers understand
calling sequence requirements without having to trace downstream implementation
details.

## Examples

Bad:

```cpp
// Bad: Lacks documentation of module lifecycle preconditions.
void RegisterEncoders();
```

Good:

```cpp
// Good: Precondition and required initialization ordering are explicit.
// Can be called only after CFX_GEModule::Create().
void RegisterEncoders();
```
