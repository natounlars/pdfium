---
name: pdfium/remove-unused-gn-imports-and-defines
description: When removing code or refactoring build targets in GN files, remove unused import(...) statements, conditional blocks, and obsolete defines entries
rubric: readability
severity: nit
---

**Rule.** When removing code or refactoring build targets in GN build files,
remove any corresponding import(...) statements, conditional build flag blocks
(such as if (build_with_chromium)), and obsolete defines entries that are no
longer used by any target in the file.

**Why.** Unused import(...) statements and dead defines entries clutter build
configurations, create unnecessary GN file dependencies, and mislead developers
about which configurations and preprocessor flags are actively supported.

## Examples

Bad:

```cpp
import("//build_overrides/build.gni")
import("../../pdfium.gni")

template("pdfium_fuzzer") {
  ...
  if (build_with_chromium) {
    defines += [ "BUILD_WITH_CHROMIUM" ]
  }
}
```

Good:

```cpp
import("../../pdfium.gni")

template("pdfium_fuzzer") {
  ...
}
```
