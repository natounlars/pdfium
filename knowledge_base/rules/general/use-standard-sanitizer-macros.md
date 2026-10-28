---
name: pdfium/use-standard-sanitizer-macros
description: When conditioning code or build settings on sanitizers, use standard //build macros (ADDRESS_SANITIZER, MEMORY_SANITIZER) rather than defining custom preprocessor macros in BUILD.gn
rubric: readability
severity: should_fix
---

**Rule.** Do not define custom sanitizer preprocessor macros (such as
PDF_ENABLE_ASAN or PDF_ENABLE_MSAN) in BUILD.gn. Use the standard preprocessor
macros provided by //build (ADDRESS_SANITIZER, MEMORY_SANITIZER,
UNDEFINED_SANITIZER, THREAD_SANITIZER, LEAK_SANITIZER) in source code instead.

**Why.** The shared //build toolchain automatically defines standard
preprocessor macros when the corresponding sanitizer build flags (is_asan,
is_msan, is_ubsan, etc.) are active. Defining project-specific custom macros in
BUILD.gn creates redundant build configuration and leads to inconsistent macro
usage.

## Examples

Bad:

```cpp
# In BUILD.gn
if (is_asan) {
  defines += [ "PDF_ENABLE_ASAN" ]
}
if (is_msan) {
  defines += [ "PDF_ENABLE_MSAN" ]
}
```

Good:

```cpp
// In source code
#if defined(ADDRESS_SANITIZER) || defined(MEMORY_SANITIZER)
// ...
#endif
```
