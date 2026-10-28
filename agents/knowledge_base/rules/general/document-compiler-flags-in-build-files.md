---
name: pdfium/document-compiler-flags-in-build-files
description: When adding or modifying custom compiler flags or warning overrides in GN build files, precede them with an explanatory comment or policy link
rubric: readability
severity: nit
---

**Rule.** When configuring custom compiler flags, warning options, or diagnostic
overrides (such as in `cflags`, `cflags_cc`, `cflags_c`, or `ldflags`) in GN
build files (`BUILD.gn`, `*.gni`), document each flag with an explanatory
comment detailing its purpose or a link to the governing style guide/upstream
policy. Do not add non-standard compiler warning flags or diagnostic
suppressions without clarifying rationale.

**Why.** Custom compiler warning flags, strictness settings, and diagnostic
suppressions alter compiler behavior across toolchains. Explanatory comments and
policy links ensure future maintainers understand why specific diagnostics are
enforced or bypassed and prevent accidental removal during toolchain migrations.

## Examples

Bad:

```cpp
if (is_clang) {
  cflags += [ "-Wctad-maybe-unsupported" ]
}
```

Good:

```cpp
if (is_clang) {
  # Enforce style guide decision regarding CTAD usage:
  # https://google.github.io/styleguide/cppguide.html#CTAD
  cflags += [ "-Wctad-maybe-unsupported" ]
}
```
