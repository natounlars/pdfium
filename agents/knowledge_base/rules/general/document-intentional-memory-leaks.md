---
name: pdfium/document-intentional-memory-leaks
description: When intentionally leaking heap allocations (such as function-local static objects allocated via new), add an explanatory comment stating the deliberate leak and lifecycle rationale
rubric: readability
severity: nit
---

**Rule.** When intentionally leaking heap-allocated memory (such as
function-local static variables or singletons instantiated with new that cannot
safely participate in standard destruction lifecycles), add an explanatory
comment stating that the leak is deliberate and explaining why standard
lifecycle destruction or caller ownership transfer cannot be used.

**Why.** Static dynamic allocations without a corresponding delete or RAII
wrapper appear to reviewers and static analysis tools as accidental memory leaks
or missed cleanups. An explanatory comment clarifies developer intent and
explains the lifecycle constraints.

## Examples

Bad:

```cpp
FPDF_EXPORT void* FPDF_CALLCONV FPDF_GetArrayBufferAllocatorSharedInstance() {
  static auto* s_allocator = new CFX_V8ArrayBufferAllocator();
  return s_allocator;
}
```

Good:

```cpp
FPDF_EXPORT void* FPDF_CALLCONV FPDF_GetArrayBufferAllocatorSharedInstance() {
  // Deliberately leaked. This allocator is used outside of the library
  // initialization / destruction lifecycle, and the caller does not take
  // ownership of the object. Thus there is no existing way to delete this.
  static auto* s_allocator = new CFX_V8ArrayBufferAllocator();
  return s_allocator;
}
```
