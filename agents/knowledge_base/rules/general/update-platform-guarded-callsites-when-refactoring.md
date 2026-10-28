---
name: pdfium/update-platform-guarded-callsites-when-refactoring
description: 'When refactoring, renaming, or modifying function signatures and types, update all call sites within platform-guarded #if BUILDFLAG(IS_...) blocks across all operating systems'
rubric: correctness
severity: blocking
---

**Rule.** When refactoring, renaming, or modifying signatures of functions,
methods, or classes, inspect and update all call sites within platform-specific
conditional compilation blocks (such as `#if BUILDFLAG(IS_APPLE)` or `#if
BUILDFLAG(IS_WIN)`). Do not rely solely on local builds on the host operating
system, as inactive platform branches are skipped during local compilation and
cause trybot build breakages.

**Why.** Code guarded by platform macros (such as `#if BUILDFLAG(IS_APPLE)`) is
omitted by the compiler when building on other development operating systems.
Outdated call sites inside inactive platform branches silently go undetected
during local compilation and break remote continuous integration builders.

## Examples

Bad:

```cpp
// After refactoring GenKey() into UniqueKeyGen constructor:
#if BUILDFLAG(IS_APPLE)
  GenKey(&keygen, pFont, matrix, dest_width, anti_alias, /*bNative=*/false);
  auto FaceGlyphsKey2 = ByteString(ByteStringView(keygen.span()));
#endif
```

Good:

```cpp
#if BUILDFLAG(IS_APPLE)
  UniqueKeyGen keygen2(pFont, matrix, dest_width, anti_alias,
                       /*bNative=*/false);
  auto FaceGlyphsKey2 = ByteString(ByteStringView(keygen2.span()));
#endif
```
