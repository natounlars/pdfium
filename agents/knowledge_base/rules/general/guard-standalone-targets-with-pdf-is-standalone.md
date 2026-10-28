---
name: pdfium/guard-standalone-targets-with-pdf-is-standalone
description: When defining or aggregating standalone-only build targets or test dependencies in GN files, guard them with if (pdf_is_standalone) to avoid building them in embedders
rubric: correctness
severity: should_fix
---

**Rule.** Guard standalone-only build targets, test executables, and
dependencies (such as samples, fuzzers, and test runners) with if
(pdf_is_standalone) in GN build files. Do not unconditionally add standalone
tools or sample dependencies to reachable build groups (like pdfium_all or
default) that embedders compile.

**Why.** Embedders such as Chromium embed PDFium with pdf_is_standalone = false.
Unconditionally including standalone samples, fuzzers, or test utilities in
reachable target groups forces embedder builds to compile unnecessary
executables, slowing down build times and risking build failures when embedders
lack standalone dependencies.

## Examples

Bad:

```cpp
group("pdfium_all") {
  testonly = true
  deps = [
    ":pdfium_diff",
    ":pdfium_embeddertests",
    ":pdfium_unittests",
    "samples",
    "testing/fuzzers",
    "testing/tools:test_runner_py",
  ]
}
```

Good:

```cpp
group("pdfium_all") {
  testonly = true
  deps = [
    ":pdfium_diff",
    ":pdfium_embeddertests",
    ":pdfium_unittests",
  ]
  if (pdf_is_standalone) {
    deps += [
      ":fuzzers",
      ":samples",
      "testing/tools:test_runner_py",
    ]
  }
}
```
