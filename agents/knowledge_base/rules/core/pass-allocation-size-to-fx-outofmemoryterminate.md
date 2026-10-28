---
name: pdfium/core/pass-allocation-size-to-fx-outofmemoryterminate
description: When implementing non-failing allocators or OOM handlers, check for allocation failure and invoke FX_OutOfMemoryTerminate() passing the requested byte size rather than 0
rubric: correctness
severity: should_fix
---

**Rule.** When implementing non-failing allocators or fallback allocation shims
(such as malloc() or calloc() when PartitionAlloc is disabled), ensure they
uphold the non-null contract by checking for allocation failure and terminating
via FX_OutOfMemoryTerminate(). When invoking FX_OutOfMemoryTerminate(), always
pass the actual requested allocation size in bytes rather than 0 or a dummy
value so crash reports accurately capture the failure diagnostics.

**Why.** Callers of non-failing allocators assume returned pointers are never
null and omit null checks, so returning nullptr on OOM leads to null-pointer
dereferences. Passing the actual byte size to FX_OutOfMemoryTerminate()
preserves the failed allocation size as an exception parameter in crash dumps
for diagnostic triage.

## Examples

Bad:

```cpp
// Returning unchecked fallback allocation or passing 0 on OOM:
void* FX_ArrayBufferAllocate(size_t length) {
#if defined(FX_MEMORY_USE_PA)
  return GetArrayBufferPartitionAllocator().root()->Alloc(length);
#else
  return calloc(length, 1);  // Returns nullptr on OOM
#endif
}

void* AllocFallback(size_t size) {
  void* ptr = malloc(size);
  if (!ptr)
    FX_OutOfMemoryTerminate(0);  // Obscures allocation size
  return ptr;
}
```

Good:

```cpp
// Enforce non-null return and record actual allocation size on OOM:
void* FX_ArrayBufferAllocate(size_t length) {
#if defined(FX_MEMORY_USE_PA)
  return GetArrayBufferPartitionAllocator().root()->Alloc(length);
#else
  void* result = calloc(length, 1);
  if (!result)
    FX_OutOfMemoryTerminate(length);
  return result;
#endif
}

void* AllocFallback(size_t size) {
  void* ptr = malloc(size);
  if (!ptr)
    FX_OutOfMemoryTerminate(size);
  return ptr;
}
```
