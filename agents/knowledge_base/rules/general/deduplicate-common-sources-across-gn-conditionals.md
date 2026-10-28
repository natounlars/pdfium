---
name: pdfium/deduplicate-common-sources-across-gn-conditionals
description: When configuring conditional branches in GN build files, factor common sources or dependencies into the enclosing scope instead of duplicating them across branches
rubric: design
severity: nit
---

**Rule.** In GN build files (`BUILD.gn` and `*.gni`), do not list the same
source file, header, or dependency redundantly across both `if` and `else`
branches. Factor out common entries and append them to `sources` or `deps` once
in the enclosing target or conditional block.

**Why.** Duplicating identical source files or dependencies across mutually
exclusive conditional branches increases verbosity, clutters build
configuration, and introduces maintenance hazards when target contents or paths
change.

## Examples

Bad:

```cpp
if (pdf_enable_xfa_bmp) {
  if (pdf_use_skia && pdf_enable_rust_bmp) {
    sources += [
      "bmp/bmp_decoder_delegate.h",
      "bmp/skia_bmp_decoder.cpp",
    ]
  } else {
    sources += [
      "bmp/bmp_decoder.cpp",
      "bmp/bmp_decoder_delegate.h",
    ]
  }
}
```

Good:

```cpp
if (pdf_enable_xfa_bmp) {
  sources += [ "bmp/bmp_decoder_delegate.h" ]
  if (pdf_use_skia && pdf_enable_rust_bmp) {
    sources += [ "bmp/skia_bmp_decoder.cpp" ]
  } else {
    sources += [ "bmp/bmp_decoder.cpp" ]
  }
}
```
