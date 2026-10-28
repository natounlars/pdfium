---
name: pdfium/preserve-compiler-msvc-for-clang-cl
description: When refactoring compiler conditionals or removing legacy MSVC code, retain COMPILER_MSVC branches and CRT guards required by Windows clang-cl builds instead of gating strictly on COMPILER_GCC
rubric: correctness
severity: blocking
---

**Rule.** When refactoring compiler-specific preprocessor conditionals (`#if`,
`#elif`) or removing legacy MSVC (`cl.exe`) code, do not delete
`defined(COMPILER_MSVC)` or `BUILDFLAG(IS_WIN)` branches needed by `clang-cl` on
Windows. Retain `COMPILER_MSVC` guards around MSVC C runtime library (CRT)
functions (such as `_aligned_malloc()`, `_aligned_free()`), headers (such as
`<malloc.h>`), intrinsics, inlining (`__forceinline`), and crash traps
(`__debugbreak()`). Only remove pure `cl.exe` workarounds (such as code guarded
by `!defined(__clang__)`). Do not gate Clang-compatible logic strictly behind
`defined(COMPILER_GCC)` without checking `defined(__clang__)`, and do not
replace MSVC CRT functions with POSIX equivalents (such as `posix_memalign`) on
Windows.

**Why.** In Chromium and PDFium, Windows builds use `clang-cl` targeting the
MSVC environment and ABI. `clang-cl` defines `_MSC_VER` (which sets
`COMPILER_MSVC` in `build/build_config.h`) and `__clang__`, but does not define
`COMPILER_GCC`, and links against the MSVC C runtime rather than a POSIX CRT.
Removing `COMPILER_MSVC` branches, gating logic strictly behind `COMPILER_GCC`,
or assuming POSIX CRT functions (like `posix_memalign()`) causes Windows
`clang-cl` builds to take degraded fallback paths or fail to compile.

## Examples

Bad:

```cpp
// Bad: Gating inlining strictly behind COMPILER_GCC degrades Windows clang-cl builds.
#if defined(COMPILER_GCC)
#define IMMEDIATE_CRASH_ALWAYS_INLINE inline __attribute__((__always_inline__))
#else
#define IMMEDIATE_CRASH_ALWAYS_INLINE inline
#endif

// Bad: Removing COMPILER_MSVC guards breaks Windows builds linking against MSVC CRT.
void* FX_AlignedAlloc(size_t size, size_t alignment) {
  void* ptr = nullptr;
  int ret = posix_memalign(&ptr, alignment, size);
  return ret == 0 ? ptr : nullptr;
}
```

Good:

```cpp
// Good: Retain COMPILER_MSVC branch or check __clang__ alongside COMPILER_GCC.
#if defined(COMPILER_GCC) || defined(__clang__)
#define IMMEDIATE_CRASH_ALWAYS_INLINE inline __attribute__((__always_inline__))
#elif defined(COMPILER_MSVC)
#define IMMEDIATE_CRASH_ALWAYS_INLINE __forceinline
#else
#define IMMEDIATE_CRASH_ALWAYS_INLINE inline
#endif

// Good: Retain COMPILER_MSVC CRT functions (_aligned_malloc) needed for clang-cl.
void* FX_AlignedAlloc(size_t size, size_t alignment) {
#if defined(COMPILER_MSVC)
  return _aligned_malloc(size, alignment);
#elif BUILDFLAG(IS_ANDROID)
  return memalign(alignment, size);
#else
  void* ptr = nullptr;
  return posix_memalign(&ptr, alignment, size) == 0 ? ptr : nullptr;
#endif
}
```
