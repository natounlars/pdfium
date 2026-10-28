---
name: pdfium/group-gn-target-conditional-modifications
description: When configuring GN targets under a build flag, group all variable modifications such as configs, deps, and sources into a single conditional block
rubric: readability
severity: nit
---

**Rule.** In GN build files (`BUILD.gn` and `*.gni`), group target additions and
modifications (`configs`, `deps`, `sources`, `defines`, `public_deps`, etc.)
guarded by the same build flag or condition into a single `if` block within the
target definition. Avoid introducing multiple separate `if` blocks with
identical conditions inside the same target.

**Why.** Consolidating conditional target settings into a single block keeps
feature- and platform-specific build configurations localized together,
minimizes repetitive boilerplate checks, and improves build file readability.

## Examples

Bad:

```cpp
source_set("fxge") {
  sources = [ "cfx_font.cpp" ]

  if (pdf_enable_fontations) {
    configs += [ ":skrifa_cxx_config" ]
  }

  deps = [ "../fxcrt" ]
  if (pdf_enable_fontations) {
    deps += [
      ":skrifa_cxx",
      ":skrifa_cxx_cpp",
    ]
  }
}
```

Good:

```cpp
source_set("fxge") {
  sources = [ "cfx_font.cpp" ]
  deps = [ "../fxcrt" ]

  if (pdf_enable_fontations) {
    configs += [ ":skrifa_cxx_config" ]
    deps += [
      ":skrifa_cxx",
      ":skrifa_cxx_cpp",
    ]
  }
}
```
