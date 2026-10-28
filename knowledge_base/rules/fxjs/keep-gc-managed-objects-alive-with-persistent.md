---
name: pdfium/fxjs/keep-gc-managed-objects-alive-with-persistent
description: When storing references to garbage-collected objects in off-heap or engine classes to keep them alive during execution, use cppgc::Persistent<T> rather than cppgc::WeakPersistent<T>
rubric: safety
severity: should_fix
---

**Rule.** When a class member or data structure outside the GC heap needs to
ensure a garbage-collected object remains alive during execution, hold it via
cppgc::Persistent<T> rather than cppgc::WeakPersistent<T>. Reserve
cppgc::WeakPersistent<T> strictly for non-rooting weak references that
intentionally allow the referenced object to be collected.

**Why.** cppgc::WeakPersistent<T> does not act as a garbage-collection root and
will not prevent the referenced object from being collected during a GC cycle.
Accessing an object that was unexpectedly collected leads to null-dereference
crashes or use-after-free vulnerabilities.

## Examples

Bad:

```cpp
class CFXJSE_Engine {
 private:
  // Fails to root the target node; GC may collect it during execution.
  cppgc::WeakPersistent<CXFA_Node> target_;
};
```

Good:

```cpp
class CFXJSE_Engine {
 private:
  // Holds a strong root to keep the target node alive.
  cppgc::Persistent<CXFA_Node> target_;
};
```
