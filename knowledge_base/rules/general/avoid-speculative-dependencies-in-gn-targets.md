---
name: pdfium/avoid-speculative-dependencies-in-gn-targets
description: When declaring GN build targets, do not add unused dependencies or speculative placeholder conditional blocks when no sources in the target require them
rubric: readability
severity: should_fix
---

**Rule.** Do not add dependencies (deps, public_deps, or data_deps) or
speculative placeholder conditional blocks to a GN build target when none of the
target's current source files require them. Only add dependencies and
configuration blocks to build targets that actively compile or link against
those sources.

**Why.** Adding speculative dependencies or empty placeholder blocks introduces
unnecessary edges to the build graph, clutters build configuration, and can
trigger redundant builds or cache invalidations.

## Examples

Bad:

```cpp
pdfium_unittest_source_set("unittests") {
  ...
  if (pdf_enable_brotli) {
    sources += []  # TODO: Add Brotli unit test source files once implemented.
    deps += [ "../../third_party/brotli:dec" ]
  }
}
```

Good:

```cpp
pdfium_unittest_source_set("unittests") {
  ...
}
```
