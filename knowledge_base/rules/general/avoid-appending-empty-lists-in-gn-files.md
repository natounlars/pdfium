---
name: pdfium/avoid-appending-empty-lists-in-gn-files
description: In GN build files (`BUILD.gn`, `*.gni`), do not write redundant empty list assignments or appends (`= []`, `+= []`); use standalone `TODO` comments for planned additions
rubric: readability
severity: nit
---

**Rule.** In GN build files (`BUILD.gn` and `*.gni`), do not write redundant
empty list assignments (such as `sources = []` or `deps = []`) or appends (such
as `sources += []`, `deps += []`, or `configs += []`) inside target definitions
or conditional blocks. GN targets do not require empty lists when no compilation
units or dependencies are defined. If leaving a placeholder for future
additions, omit the no-op assignment and document planned changes with a
standalone `# TODO(...)` comment instead.

**Why.** GN targets, templates, and conditional blocks cleanly handle omitted
variable definitions. Initializing or appending empty lists creates unnecessary
boilerplate and no-op statements that clutter build files. Standalone `# TODO`
comments communicate planned feature work clearly without leaving placeholder
assignments.

## Examples

Bad:

```cpp
// Redundant empty list initialization in conditional block
if (current_cpu == "x86" || current_cpu == "x64") {
  sources = []
  deps = [ ":skia_opts_avx" ]
}

// No-op empty list append as a placeholder
if (pdf_enable_brotli) {
  sources += []  # TODO(https://crbug.com/475855993): Add Brotli source files here.
  deps += [ "../../third_party/brotli:dec" ]
}
```

Good:

```cpp
// Omit unnecessary empty sources initialization
if (current_cpu == "x86" || current_cpu == "x64") {
  deps = [ ":skia_opts_avx" ]
}

// Document planned additions with a standalone TODO comment
if (pdf_enable_brotli) {
  # TODO(https://crbug.com/475855993): Add Brotli source files here once
  # Brotli support is implemented.
  deps += [ "../../third_party/brotli:dec" ]
}
```
