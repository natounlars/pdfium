---
name: pdfium/explicit-gn-dependencies-and-group-targets
description: In GN build files, declare direct dependencies in consuming targets' deps rather than aggregating targets or public_deps, and encapsulate shared bundles in group() targets
rubric: design
severity: should_fix
---

**Rule.** In GN build files (`BUILD.gn` and `*.gni`), explicitly declare direct
dependencies on external, third-party, and library targets directly in the
specific `source_set` or target that consumes their headers and symbols, rather
than in top-level aggregating targets (such as `component("pdfium")`) or relying
on transitive dependencies. Place dependencies in `deps` rather than
`public_deps` unless the target's public headers expose headers or types from
that dependency to downstream callers. When a set of dependencies is shared
across multiple targets or requires conditional selection (e.g., build flags),
encapsulate the dependency set in a `group()` target rather than passing
dependencies through `config()` targets.

**Why.** Declaring direct dependencies on the specific consuming source sets
enforces proper build layering, adheres to Include-What-You-Use (IWYU) at the
build system level, and ensures modular targets can be compiled and refactored
independently. Restricting dependencies to `deps` prevents leaking internal
implementation headers into downstream targets, while `group()` targets provide
the standard GN mechanism for bundling and forwarding shared dependency sets
(which `config()` targets cannot carry).

## Examples

Bad:

```cpp
// Variant 1: Declaring dependencies in top-level aggregating target instead of consuming source_set
// In root BUILD.gn:
component("pdfium") {
  deps = [
    "//base/allocator/partition_allocator:partition_alloc",
    "core/fxcrt",
    "fxjs",
  ]
}

// Variant 2: Exposing internal dependencies in public_deps
// In core/fxcrt/BUILD.gn:
pdfium_source_set("fxcrt") {
  public_deps = [
    "../../third_party:pdfium_base",
    "//third_party/fast_float",  # Internal dependency exposed publicly
  ]
}
```

Good:

```cpp
// Variant 1: Scoped directly to the consuming target
// In core/fxcrt/BUILD.gn:
source_set("fxcrt") {
  deps = [
    "//base/allocator/partition_allocator:partition_alloc",
  ]
}
// In root BUILD.gn:
component("pdfium") {
  deps = [
    "core/fxcrt",
    "fxjs",
  ]
}

// Variant 2: Direct internal deps in deps; shared conditional bundles in group()
// In third_party/BUILD.gn:
if (pdf_use_partition_alloc) {
  group("pdfium_pa") {
    public_deps = [ "//base/allocator/partition_allocator/src/partition_alloc:raw_ptr" ]
    deps = [ "//base/allocator/partition_allocator/src/partition_alloc" ]
  }
}
// In core/fxcrt/BUILD.gn:
pdfium_source_set("fxcrt") {
  deps = [ "//third_party/fast_float" ]
  public_deps = [ "../../third_party:pdfium_base" ]
  if (pdf_use_partition_alloc) {
    public_deps += [ "../../third_party:pdfium_pa" ]
  }
}
```
