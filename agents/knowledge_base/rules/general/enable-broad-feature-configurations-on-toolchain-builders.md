---
name: pdfium/enable-broad-feature-configurations-on-toolchain-builders
description: When adding Starlark CI or try builders for new compiler toolchains or language standards, enable comprehensive feature configurations like XFA and Skia
rubric: testing
severity: should_fix
---

**Rule.** When defining new CI or try builders in Starlark configuration files
(`*.star`) to evaluate new compiler toolchains, compiler versions, or language
standards (such as C++23), configure them with major optional features enabled
(such as `xfa` and `skia`). Do not configure new toolchain builders with a
minimal or core-only build configuration.

**Why.** A minimal core builder only compiles default modules and misses build
breakage or standard incompatibilities in conditionally compiled subsystems.
Enabling feature-rich configurations like XFA and Skia maximizes codebase
coverage and detects toolchain issues across all major PDFium components.

## Examples

Bad:

```cpp
# Minimal builder for C++23 leaves XFA and Skia unexercised against the new standard
add_entries_for_builder(
    name = "linux_cxx23",
    category = "main|linux",
    swarm_tests = True,
)
```

Good:

```cpp
# Enable major feature flags (XFA and Skia) to test maximum codebase coverage
add_entries_for_builder(
    name = "linux_xfa_skia_cxx23",
    category = "skia|linux",
    short_name = "xfa",
    swarm_tests = True,
)
```
