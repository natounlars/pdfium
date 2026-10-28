---
name: pdfium/use-upstream-gn-source-list-variables
description: When configuring third-party library sources in GN build files, use upstream-provided .gni source list variables instead of manually listing individual file paths
rubric: readability
severity: should_fix
---

**Rule.** In GN build files for third-party libraries (such as Skia), use
upstream-provided .gni source list variables rather than manually enumerating
individual source file paths. Import the upstream .gni file and assign or append
its source list variables to `sources`.

**Why.** Referencing upstream .gni source list variables ensures that file
additions, renames, and deletions made upstream are automatically incorporated
during dependency rolls, avoiding manual maintenance and component build
breakages.

## Examples

Bad:

```cpp
# Manually listing individual third-party source files
sources += [
  "//third_party/skia/src/ports/SkTypeface_proxy.cpp",
  "//third_party/skia/src/ports/SkTypeface_proxy.h",
]
```

Good:

```cpp
# Using upstream .gni source list variables
sources += skia_ports_typeface_proxy_sources
```
