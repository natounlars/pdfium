---
name: pdfium/avoid-redundant-prerequisite-flags-in-gn-conditions
description: When writing GN build conditions, omit redundant prerequisite flags already asserted by a feature flag and check only the feature flag
rubric: readability
severity: nit
---

**Rule.** In GN build files (`BUILD.gn` and `*.gni`), do not write redundant
compound conditions (such as `if (pdf_use_skia && pdf_enable_rust_bmp)`) when a
feature flag already asserts or guarantees its prerequisite build arguments.
Test only the specific feature flag directly in target and configuration
conditionals.

**Why.** Prerequisite dependencies between build flags are centralized and
asserted in `.gni` files (such as asserting that `pdf_enable_rust_bmp` requires
`pdf_use_skia`). Compounding prerequisite flags in downstream target
conditionals adds redundant logic and clutters build files.

## Examples

Bad:

```cpp
if (pdf_use_skia && pdf_enable_rust_bmp) {
  sources += [
    "bmp/skia_bmp_decoder.cpp",
    "bmp/skia_bmp_decoder.h",
  ]
  deps += [ "//skia" ]
}
```

Good:

```cpp
if (pdf_enable_rust_bmp) {
  sources += [
    "bmp/skia_bmp_decoder.cpp",
    "bmp/skia_bmp_decoder.h",
  ]
  deps += [ "//skia" ]
}
```
