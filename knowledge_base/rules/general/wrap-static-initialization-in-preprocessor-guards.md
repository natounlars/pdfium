---
name: pdfium/wrap-static-initialization-in-preprocessor-guards
description: When conditionally compiling a function body with preprocessor guards, wrap local static state variables and initialization checks inside the conditional block
rubric: readability
severity: nit
---

**Rule.** When conditionally compiling the entire implementation of a function,
wrap local static state variables, `std::once_flag` objects, and initialization
guard checks inside the `#if` preprocessor directive so the function becomes an
empty no-op when the feature or platform is disabled.

**Why.** Leaving local static state variables and check logic outside the
preprocessor guard when the inner body is conditionally compiled causes
unnecessary thread-safe static initialization and dead branching at runtime on
platforms or configurations where the feature is disabled.

## Examples

Bad:

```cpp
void FX_InitializeMemoryAllocators() {
  static bool s_partition_allocators_initialized = false;
  if (!s_partition_allocators_initialized) {
#if defined(FX_MEMORY_USE_PA)
    pdfium::base::PartitionAllocGlobalInit(FX_OutOfMemoryTerminate);
    GetGeneralPartitionAllocator().init();
#endif  // defined(FX_MEMORY_USE_PA)
    s_partition_allocators_initialized = true;
  }
}
```

Good:

```cpp
void FX_InitializeMemoryAllocators() {
#if defined(FX_MEMORY_USE_PA)
  static bool s_partition_allocators_initialized = false;
  if (!s_partition_allocators_initialized) {
    pdfium::base::PartitionAllocGlobalInit(FX_OutOfMemoryTerminate);
    GetGeneralPartitionAllocator().init();
    s_partition_allocators_initialized = true;
  }
#endif  // defined(FX_MEMORY_USE_PA)
}
```
