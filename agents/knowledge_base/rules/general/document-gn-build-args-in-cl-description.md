---
name: pdfium/document-gn-build-args-in-cl-description
description: When introducing or modifying GN build arguments in declare_args, explain the new or changed flags and their purpose in the CL description
rubric: readability
severity: should_fix
---

**Rule.** When introducing, renaming, or modifying GN build arguments (such as
variables declared within declare_args() in *.gni or BUILD.gn files), explicitly
mention and explain the flags and their purpose in the CL description. Provide
clear context on what feature or dependency the flag toggles and why the build
configuration change is necessary.

**Why.** Build arguments alter compile-time feature sets, dependencies, and
configuration toggles across build targets. Documenting flag changes in the CL
description ensures reviewers understand the build impact and preserves
historical context for future debugging and build maintenance.

## Examples

Bad:

```cpp
# CL Description:
Add brotli compression support to the build.

# pdfium.gni
declare_args() {
  pdf_enable_brotli = false
}
```

Good:

```cpp
# CL Description:
Add brotli compression support to the build.

This introduces the `pdf_enable_brotli` build argument (default false)
to allow building PDFium with brotli decompression support.

# pdfium.gni
declare_args() {
  pdf_enable_brotli = false
}
```
