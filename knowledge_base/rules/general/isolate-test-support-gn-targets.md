---
name: pdfium/isolate-test-support-gn-targets
description: When sharing test helpers or fixtures across directories in BUILD.gn, place them in a dedicated test_support source_set instead of depending on test suites
rubric: design
severity: should_fix
---

**Rule.** When sharing test helpers, mocks, or fixtures across directories, move
them into a dedicated `source_set` (such as `test_support`, `unit_test_support`,
or `embedder_test_support`) with `testonly = true`. Do not depend directly on
another directory's test suite target (`pdfium_unittest_source_set` or
`pdfium_embeddertest_source_set`) or loosen test suite visibility rules to
expose test internals.

**Why.** Test suite source sets have visibility restricted to the root test
runner binaries (`//:*`), preventing cross-suite dependencies that cause
duplicate symbol definitions or cyclic dependencies. Dedicated `test_support`
targets allow reusable test utilities to be shared cleanly between modules
without polluting production code or test suite targets.

## Examples

Bad:

```cpp
# In fpdfsdk/formfiller/BUILD.gn:
pdfium_embeddertest_source_set("embeddertests") {
  sources = [ "cffl_combobox_embeddertest.cpp" ]
  deps = [
    ":formfiller",
    "../pwl:embeddertests",
  ]
}
```

Good:

```cpp
# In fpdfsdk/pwl/BUILD.gn:
source_set("embedder_test_support") {
  testonly = true
  sources = [
    "cpwl_combo_box_embeddertest.cpp",
    "cpwl_combo_box_embeddertest.h",
  ]
  deps = [ ... ]
}

# In fpdfsdk/formfiller/BUILD.gn:
pdfium_embeddertest_source_set("embeddertests") {
  sources = [ "cffl_combobox_embeddertest.cpp" ]
  deps = [
    ":formfiller",
    "../pwl:embedder_test_support",
  ]
}
```
