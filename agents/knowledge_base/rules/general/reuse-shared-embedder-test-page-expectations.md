---
name: pdfium/reuse-shared-embedder-test-page-expectations
description: When asserting blank or standard page rendering in embedder tests, reuse existing expectation constants from testing/embedder_test_constants.h instead of checking in duplicate PNG files
rubric: readability
severity: should_fix
---

**Rule.** In embedder tests, reuse existing shared expectation constants and
image basenames from `testing/embedder_test_constants.h` (such as
`pdfium::kBlankPage200x200Png`, `pdfium::kBlankPage612By792Png`, or
`pdfium::kHelloWorldPng`) when asserting blank or standard page rendering. Do
not check in redundant golden PNG files or introduce ad-hoc image names when an
existing standard expectation already exists.

**Why.** Reusing shared expectation constants and golden image files prevents
repository bloat from duplicate binary image assets. It also clarifies test
intent by making it immediately clear that the expected rendering is a standard
blank or known reference page.

## Examples

Bad:

```cpp
// Adds a new duplicate PNG expectation file for an unrendered or blank page.
CompareBitmap(bitmap.get(), "hello_world_brotli_disabled");
```

Good:

```cpp
// Reuses the existing shared blank page expectation constant.
CompareBitmap(bitmap.get(), pdfium::kBlankPage200x200Png);
```
